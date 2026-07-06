# 產生含 Disassembly 的 .list 檔（VSCode STM32 Extension）

## 問題

VSCode STM32 Extension 產生的 `CMakeLists.txt` 預設只會在 build 後產生 `.hex` 和 `.bin`，不會像 CubeIDE 一樣自動產生 `.list` 檔。

## 修改方式

找到 `CMakeLists.txt` 底部的 `POST_BUILD` 區塊，加入第四行 `COMMAND`：

```cmake
# 原本
add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${CMAKE_PROJECT_NAME}>
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_PROJECT_NAME}.bin
)

# 修改後（加入最後一行）
add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${CMAKE_PROJECT_NAME}>
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_PROJECT_NAME}.bin
    COMMAND ${CMAKE_OBJDUMP} -h -S $<TARGET_FILE:${CMAKE_PROJECT_NAME}> > ${CMAKE_PROJECT_NAME}.list
)
```

## 指令說明

```
${CMAKE_OBJDUMP} -h -S <target.elf> > <output.list>
```

| 部分 | 說明 |
|------|------|
| `${CMAKE_OBJDUMP}` | CMake 自動找到的 `arm-none-eabi-objdump` |
| `-h` | 顯示各 section 的 header（`.text`、`.data` 等的大小與位址） |
| `-S` | 混合顯示 C 原始碼與對應的 disassembly |
| `$<TARGET_FILE:...>` | build 產生的 `.elf` 檔路徑 |
| `> ${CMAKE_PROJECT_NAME}.list` | 將輸出重導向到 `.list` 檔 |

### `-S` 的前提條件

`-S` 需要 debug 資訊才能對應到 C 原始碼。`CMakeLists.txt` 的 Debug 設定預設已有：

```cmake
$<$<CONFIG:Debug>:-O0 -g3 -ggdb>
```

- Release build：`.list` 仍會產生 disassembly，但**不會顯示 C 原始碼**。
- Debug build：`.list` 會**混合顯示 C 原始碼與 assembly**，方便對照。

## 結果

Build 完成後，`.list` 檔會出現在 `build/Debug/` 或 `build/Release/` 目錄下，例如：

```
build/Debug/inline_asm1.list
```

檔案內容範例：

```
Disassembly of section .text:

08000000 <main>:
main.c:24
    __asm volatile("LDR R1, =#0x20001000");
 8000000:  f04f 4100  mov.w  r1, #2147487744  ; 0x20001000
main.c:25
    __asm volatile("LDR R2, =#0x20001004");
 8000004:  f04f 4200  mov.w  r2, #2147487748  ; 0x20001004
...
```

## 備註

`POST_BUILD` 是 CMake 的事件鉤子，綁定在 target 上，build 完成後**自動執行**，不需要手動呼叫。
