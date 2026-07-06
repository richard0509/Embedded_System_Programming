# printf("%d") 在 SWO 沒輸出的 debug 紀錄

## 問題現象

- `printf("Hello World!\n")` → SWO 正常顯示 ✓
- `printf("size of char is %d\n", (int)sizeof(char))` → **完全沒輸出** ✗
- 兩種版本看起來只差在有沒有格式化參數

## 環境

- MCU：STM32F407（Cortex-M4 + 單精度 FPU）
- IDE：VSCode + STM32 extension（用 extension 建立 empty project）
- Toolchain：arm-none-eabi-gcc（透過 CMake）
- Debug：Cortex-Debug + ST-Link
- 輸出方式：SWO/ITM stimulus port 0（在 `_write` 裡呼叫 `ITM_SendChar`）

## 排查過程（含走錯的方向，留作教訓）

### 嘗試 1：Buffer 假設 ❌

**假設**：`printf` 帶格式化參數時 newlib 會 `malloc` 一個 line buffer 給 stdout，而 heap 太小（`_Min_Heap_Size = 0x200`）導致 malloc 失敗 → 字元卡在 buffer 裡。

**做法**：在 `main` 開頭加 `setvbuf(stdout, NULL, _IONBF, 0);` 關掉 buffer。

**結果**：沒效。

**為什麼錯**：`printf("Hello World!\n")` 之所以能輸出，是因為 GCC 把它優化成 `puts()`，根本沒走 vfprintf 路徑、也沒碰 buffer。所以「buffer 失敗」這條線本來就不成立。

### 嘗試 2：weak symbol 被覆蓋 ❌

**假設**：`_write` 加了 `__attribute__((weak))`，配 `--specs=nosys.specs` 時 libnosys 提供強符號 `_write`（return -1），會壓過使用者的 weak 版本。

**怎麼驗證**：在 `ITM_SendChar` 第一行設斷點，看 printf 執行時斷點有沒有打到。

**結果**：斷點**沒打到**，但程式也沒進 `for(;;);` — **卡住了**。

### 嘗試 3：發現 HardFault ✓ 方向找對

按下 debugger 的 Pause 看 PC，發現程式卡在 startup 的 `b Infinite_Loop`（[startup_stm32f407xx.S:113](Src/startup_stm32f407xx.S#L113)）。

`Infinite_Loop` 是 `Default_Handler` 的尾巴。startup 裡所有 fault handler（HardFault、UsageFault 等）都是 weak alias 到 `Default_Handler`。

**結論**：程式觸發了某種 fault。

### 嘗試 4：FPU 沒啟用 ✓ 真正兇手

**怎麼想到的**：

- 編譯旗標包含 `-mfloat-abi=hard`（在 [cmake/gnu-tools-for-stm32.cmake:33](cmake/gnu-tools-for-stm32.cmake#L33)）→ GCC 會 emit 真正的 FPU 指令
- CMakeLists 裡有 `-u _printf_float` → 把浮點版 vfprintf 連進來，連 `%d` 也會走到含 FPU 指令的 code path
- startup 的 `bl SystemInit` 會呼叫 `SystemInit`，但 [startup_stm32f407xx.S:505](Src/startup_stm32f407xx.S#L505) 只有 `.weak SystemInit` 沒有實作 → linker 把它解成 nop → **FPU 從未被啟用**
- FPU 沒啟用就執行 FPU 指令 → **UsageFault → 跳到 HardFault → Default_Handler 死迴圈**

**驗證**：在 main 開頭加上 FPU 啟用程式碼：

```c
*((volatile uint32_t*)0xE000ED88) |= (0xFu << 20);  // CPACR: CP10/CP11 = full access
__asm volatile("dsb");
__asm volatile("isb");
```

**結果**：`printf("%d")` 開始正常輸出 ✓ 確認是 FPU 沒啟用。

## 根本原因

| 環節 | 狀態 | 影響 |
|---|---|---|
| `-mfloat-abi=hard` | 寫死在 toolchain cmake | GCC emit FPU 指令 |
| `--specs=nosys.specs`（完整 newlib） | vfprintf 內含浮點 code path | 即使只用 `%d`，函式內部仍有 float 處理碼，會被編譯成 FPU 指令 |
| `SystemInit` 是空的 weak symbol | 啟動時沒人初始化 FPU | FPU 永遠關著 |

兩個條件加起來就是地雷。`puts`（被優化過的 `printf("Hello\n")`）剛好不碰 FPU，所以「Hello World」能跑造成假象，誤以為 SWO 設定有問題。

> **澄清 `-u _printf_float` 的角色**：debug 過程中我曾經叫使用者把這個 flag 註解掉測試，結果沒效，當時誤以為它是兇手之一。實際上它**只在 `--specs=nano.specs`（newlib-nano）時有意義** — nano 版預設用整數 vfprintf 處理 `%f` 會印出 `<float>` 之類的東西，需要 `-u _printf_float` 才會把浮點版連進來。在 `--specs=nosys.specs`（完整 newlib）下，vfprintf 本來就含浮點，這個 flag **是 no-op**（加不加都一樣）。所以這個 flag 跟 FPU fault **完全無關**，是個誤導項目。

## 為什麼 working project 沒事

對照組是用 STM32CubeIDE 建立、再拿到 VSCode 用的 CMake project（[chapter8_cube/001HelloWorld](../../chapter8_cube/001HelloWorld/)）。差別：

| | 壞掉的（VSCode extension empty project） | 會動的（CubeIDE 建立） |
|---|---|---|
| `-mfloat-abi` | `hard`（toolchain cmake 寫死） | **空**（預設 soft） |
| libc specs | `nosys.specs`（完整 newlib） | `nano.specs` |
| `-u _printf_float` | 有（但在 `nosys.specs` 下是 no-op） | 沒有（搭配 nano，所以 `%f` 不會工作） |

用 soft ABI 時 GCC **完全不 emit FPU 指令**，全部用整數 ALU + 軟體 helper（如 `__aeabi_d2iz`）算浮點。FPU 開不開都無所謂，當然不會 fault。

## 解法（三選一）

### A. 在 main 開頭啟用 FPU（最直接）

```c
int main(void)
{
    *((volatile uint32_t*)0xE000ED88) |= (0xFu << 20);
    __asm volatile("dsb");
    __asm volatile("isb");
    // ... 之後正常用 printf
}
```

### B. 把 toolchain 改成 soft ABI（最終採用）

編輯 [cmake/gnu-tools-for-stm32.cmake:33](cmake/gnu-tools-for-stm32.cmake#L33)：

```cmake
# 原本
set(CPU_FLAGS -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard)
# 最小修改：只拿掉 -mfloat-abi=hard 就夠了
set(CPU_FLAGS -mcpu=cortex-m4 -mfpu=fpv4-sp-d16)
```

> `-mfpu=fpv4-sp-d16` 留著也沒問題。它只是宣告「目標硬體有這個 FPU」；沒有 `-mfloat-abi=hard` 配合，GCC 預設走 soft ABI，完全無視 `-mfpu`、不 emit 任何 FPU 指令。

優點：完全不用煩惱 FPU。缺點：浮點運算變慢（軟體模擬）。對 printf 整數的應用感覺不出差別。

### C. 寫一個正規的 SystemInit（最乾淨，但要新增檔案）

在 `Src/` 加一個 `system_stm32f4xx.c`：

```c
#include <stdint.h>
void SystemInit(void)
{
    /* CPACR: CP10/CP11 full access */
    *((volatile uint32_t*)0xE000ED88) |= (0xFu << 20);
}
```

startup 的 `bl SystemInit` 就會自動呼叫到，main 不用加額外程式碼。這是 ST CubeMX 標準做法。

## 學到的教訓

1. **GCC 會把 `printf("固定字串\n")` 優化成 `puts()`**。這條捷徑不碰 vfprintf，所以「Hello World 能印」**不代表** printf 路徑沒問題。debug 時不要用沒格式化參數的 printf 當 sanity check。

2. **看到「程式跑到一半沒反應」要先按 Pause 看 PC**。這次卡在 `Infinite_Loop` 是直接證據，比任何猜測都有用。Call stack + 當前 PC 是嵌入式 debug 的第一招。

3. **`-mfloat-abi=hard` 一定要搭配啟用 FPU 的程式碼**。GCC 不會幫你檢查也不會警告。VSCode STM32 extension 的 empty project 模板有這個漏洞 — `-mfloat-abi=hard` 寫死，但沒提供 SystemInit 實作。建立新專案後**必須**自己補 FPU 啟用，否則任何 `float` 運算或浮點 printf 都會 HardFault。

4. **weak undefined symbol 的 `bl` 會被 linker 解成 nop（直接 return）**。也就是 `bl SystemInit` 在 SystemInit 沒實作時不會 link error，但也不會做任何事。容易讓人誤以為「啟動有呼叫 SystemInit 所以 FPU 應該開了」。

5. **走錯的兩條路也是有意義的**：`setvbuf` 雖然不是這次的解，但對「printf 有時看不到末段輸出」的問題有用，可以記著。weak symbol 那條路徑教會我去檢查 `_write` 是不是真的有被呼叫，雖然這次不是兇手，但這個診斷手法（在 ITM_SendChar 設斷點）後來確認 fault 修好的關鍵步驟。

## 番外：fix 完之後的續集 — `\n` 的雷

修好 FPU 之後另開了一個新專案 [chapter8_mfloat_abi/001HelloWorldmfloat](../../chapter8_mfloat_abi/001HelloWorldmfloat/) 想驗證 soft ABI 的修法（B 解法），結果**又看不到輸出**。這次是不同的雷：

```c
printf("size of char is %u", sizeof(char));   // ← 沒 \n
```

newlib 對 stdout 預設**行緩衝**，沒 `\n` 字元就一直堆在 buffer 裡。程式接著進 `for(;;);` 永遠不結束，buffer 永遠不會被 flush（因為 process 從未 exit、stdout 從未 fclose）→ SWO 永遠看不到。

**修法**：每個 printf 結尾加 `\n`，或在 main 開頭 `setvbuf(stdout, NULL, _IONBF, 0);`。

這個雷跟 FPU 雷一個重要差異：**前者是 silent failure（什麼都不發生），後者是 HardFault（程式跑進 Infinite_Loop）**。表象都是「沒輸出」，但 debug 路徑不一樣 — 看到「沒輸出 + 程式還在動 / 進到 `for(;;)`」就先懷疑 buffer。

## 用 VSCode STM32 extension 建新專案的 SOP

每次新建空專案要能透過 SWO/ITM 使用 printf，依序做以下四件事：

### 步驟 1：在 `Src/syscalls.c` 實作 ITM printf

在 `#include` 區塊下方加入 ITM 定義和 `ITM_SendChar`：

```c
// Debug Exception and Monitor Control Register base address
#define DEMCR             *((volatile uint32_t*) 0xE000EDFCU)

/* ITM register addresses */
#define ITM_STIMULUS_PORT0   *((volatile uint32_t*) 0xE0000000)
#define ITM_TRACE_EN         *((volatile uint32_t*) 0xE0000E00)

void ITM_SendChar(uint8_t ch)
{
    // Enable TRCENA
    DEMCR |= (1 << 24);

    // enable stimulus port 0
    ITM_TRACE_EN |= (1 << 0);

    // read FIFO status in bit [0]
    while (!(ITM_STIMULUS_PORT0 & 1));

    // Write to ITM stimulus port0
    ITM_STIMULUS_PORT0 = ch;
}
```

> 注意：這段只適用 Cortex-M3/M4，不支援 M0/M0+（M0 沒有 ITM，要改用 OpenOCD semihosting）。

接著把 `_write` 裡的 `__io_putchar` 改成呼叫 `ITM_SendChar`：

```c
__attribute__((weak)) int _write(int file, char *ptr, int len)
{
    int DataIdx;

    for (DataIdx = 0; DataIdx < len; DataIdx++)
    {
        // __io_putchar(*ptr++);   // 原本這行，改成下面
        ITM_SendChar(*ptr++);
    }
    return len;
}
```

### 步驟 2：改 toolchain 走 soft ABI（避開 FPU 雷）

編輯 `cmake/gnu-tools-for-stm32.cmake` 你 MCU 的那行，把 `-mfloat-abi=hard` 拿掉（或選 A/C 解法啟用 FPU）。

### 步驟 3：printf 結尾一定要加 `\n`

或在 `main` 開頭加 `setvbuf(stdout, NULL, _IONBF, 0);`。

### 步驟 4：開 debug 時啟用 SWV

1. 在 VSCode 啟動 debug session（Cortex-Debug）
2. 打開 **SWV ITM Data Console**（Debug 視窗工具列或 View → Output）
3. 點 **Configure Trace** → 勾選 **Port 0**
4. 點 **Start Trace**

四步都做完，SWO 印 `%d` `%u` `%c` `%s` `%f` 就會正常出現在 ITM Data Console。

## 之後想用硬體 FPU 加速浮點時的注意事項

目前選擇 soft ABI，浮點全部走軟體模擬（慢，一次浮點乘法幾十個 cycle）。如果未來做大量 `float` 計算想加速，要切換到硬體 FPU。

**重點：硬體 FPU 要兩件事配對才能運作，少一個都白做**

| 條件 | 控制什麼 | 不做的後果 |
|---|---|---|
| **(1) Toolchain 加 `-mfloat-abi=hard`** | GCC 是否 emit FPU 指令 | 不加 → binary 裡沒有 FPU 指令，啟用了也沒人用 |
| **(2) 啟用 FPU**（CPACR 寫 1 或寫 SystemInit） | FPU 硬體是否可用 | 不啟用 → 執行到 FPU 指令就 HardFault |

### 切換到硬體 FPU 的 SOP

1. 編輯 [cmake/gnu-tools-for-stm32.cmake:34](cmake/gnu-tools-for-stm32.cmake#L34)，加回 `-mfloat-abi=hard`：
   ```cmake
   set(CPU_FLAGS -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard)
   ```
2. 把 main 開頭那 3 行 CPACR 設定取消註解，**或**新增 `Src/system_stm32f4xx.c` 實作 `SystemInit`：
   ```c
   #include <stdint.h>
   void SystemInit(void)
   {
       *((volatile uint32_t*)0xE000ED88) |= (0xFu << 20);
   }
   ```
   後者比較乾淨（startup 的 `bl SystemInit` 會自動呼叫到，main 不用碰）。

### 三種設定組合速查

| Toolchain | FPU 啟用 | 結果 |
|---|---|---|
| 沒 `-mfloat-abi=hard` | 沒啟用 | ✓ 軟體浮點，正常但慢（**目前狀態**） |
| 沒 `-mfloat-abi=hard` | 有啟用 | ⚠️ FPU 開了沒人用，浪費（不會錯但無意義） |
| `-mfloat-abi=hard` | 沒啟用 | ❌ HardFault（最初踩的雷） |
| `-mfloat-abi=hard` | 有啟用 | ✓ 硬體浮點，快 |

## 補充：Cortex-M4 FPU 是什麼

- **FPU = Floating Point Unit**，CPU 內建專門算浮點數的硬體電路
- STM32F407 的是 **FPv4-SP**：只支援 32-bit `float`，不支援 64-bit `double`（`double` 還是會用軟體）
- 一條 FPU 指令幾個 cycle 就算完一個 `float * float`，純軟體模擬要幾十到上百 cycle
- 為了省電，FPU 預設關閉。要透過 `CPACR`（位址 `0xE000ED88`）的 bits 20–23 設成 `0b1111` 啟用（CP10、CP11 各佔 2 bits）
- 沒啟用就執行 FPU 指令會觸發 UsageFault

## 對話花的時間

從一個「printf 沒輸出」的小問題到找到根因，繞了三個錯方向才找到 HardFault → FPU 這條線。記下來下次直接跳到嘗試 3。
