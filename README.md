# ADOFAI Macro

> A Windows auto-key macro tool for *A Dance of Fire and Ice* (ADOFAI).
> Reads `.adofai` level files and automatically sends keyboard input to the game in rhythm, supporting speed changes, twirls, multi-planet, pauses, holds, midspins, and auto-play tiles.
>
> 一个 Windows 自动按键宏工具，用于《A Dance of Fire and Ice》（ADOFAI）。读取 `.adofai` 谱面并按节奏自动向游戏发送键盘输入，支持变速、转盘、多星球、停顿、长按、中旋与自动播放方块。

**Languages / 语言 / Idiomas / भाषाएँ / اللغات / Языки / 言語 / Sprachen / Langues**

[中文](#中文) · [English](#english) · [Español](#español) · [हिन्दी](#हिन्दी) · [العربية](#العربية) · [Português](#português) · [Русский](#русский) · [日本語](#日本語) · [Deutsch](#deutsch) · [Français](#français)

---

## 中文

### 1. 这个工具是什么

ADOFAI Macro 是一个 Windows 桌面程序（Win32 GUI，单窗口）。它会：

1. 扫描你指定的文件夹，列出所有 `.adofai` 谱面；
2. 解析谱面里的角度数据与动作事件；
3. 按 BPM、变速、停顿、长按、转盘、多星球、中旋、自动播放方块等规则，计算出每一个按键的精确时间；
4. 等你按下 `SPACE` 后，用 `SendInput` 按时间轴把键盘事件发给当前前台窗口（也就是游戏）。

它不是修改游戏内存的外挂，也不注入游戏进程，只是模拟键盘输入。请自行确认使用场景是否符合游戏与平台规则。

### 2. 界面一览

窗口约 660×720，固定大小。控件分布：

- **左侧列表**：显示扫描到的 `.adofai` 相对路径，单击选中。`backup.adofai` 永远排最后，其余按小写文件名字典序。
- **Select Folder**：选择扫描根目录，递归扫描子目录。
- **Select File**：添加单个 `.adofai` 文件（去重，非 `.adofai` 忽略）。
- **Refresh**：用当前根目录重新扫描。
- **Delete Debug**：清空 `debug\` 下所有文件（两次确认，保留子目录）。
- **Start**：解析选中谱面并进入「等待 SPACE」状态。
- **Pitch**：速度倍率，100 = 原速；≤0 会被强制回 100。
- **Enable Hold**：是否把 `Hold` 动作转成长按。
- **Debug**：是否在开始前写调试日志。
- **HoldTime + s/ms/us**：普通短按的按住时长，默认 100 us。
- **Custom Keymap**：重新定义按键序列。
- **状态框**：显示 `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / 错误信息。
- **右侧键位框**：显示当前键位序列（如 `Q 2 3 R O - = \ A X C [SPACE] ' , . L`）。

### 3. 快速上手（一步一步）

1. 把 `adofai_macro.exe` 放到任意文件夹并运行。
2. 程序会自动扫描 exe 所在目录下的 `.adofai`。没有的话点 **Select Folder** 选游戏谱面目录，或 **Select File** 添加单个文件。
3. 在左侧列表单击一个关卡。
4. 按需调整参数：
   - 想整体加速/减速 → 改 **Pitch**；
   - 谱面有 `Hold` 且想自动长按 → 勾 **Enable Hold**；
   - 想排查问题 → 勾 **Debug**；
   - 短按太短/太长 → 改 **HoldTime** 和单位。
5. 点 **Start**，状态框显示 `Press SPACE to start`。
6. 切到游戏，在合适的时机按 `SPACE`，宏开始执行。
7. 执行中：
   - 按 `ESC` 立即中止；
   - 按 `←` 全局偏移 −1ms，按 `→` 全局偏移 +1ms（每次按下沿触发一次）。
8. 执行结束，状态框显示 `Done, select next`，列表选择被清空，可继续选下一关。

### 4. 参数详解

#### Pitch（速度倍率）
- 100 = 原速；200 = 两倍速；50 = 半速。
- 实现方式：每段时长 `segT /= (pitch / 100)`。
- 只影响宏的发送时间轴，不改游戏本身速度。要和游戏内速度匹配时，请让两者一致。

#### Enable Hold（长按模式）
- 关闭时：所有按键都是短按，按住时长由 `HoldTime` 决定。
- 打开时：带 `Hold` 动作的地板段变成「按下 → 整段结束抬起」的长按；其前一段按键会被跳过，避免冲突。
- 长按的按下时刻是段起点 `T_before`，抬起时刻是段终点 `T`（含 Hold 额外拍与 Pause）。

#### Debug
- 勾选后，点 Start 时（在等待 SPACE 之前）就会写日志。
- 日志路径：`<exe 目录>\debug\YYYYMMDD_HHMMSS_debug.txt`，重名自动加 `_1`、`_2`。
- 内容：头部参数、每个 block 的角度/alpha/BPM/beat/segT/时间区间/动作串/键位/skip/auto/holdAutoEnd、每个计划输入事件的时间/VK/flags/所属 keyIdx。

#### HoldTime + 单位
- 普通短按的按住时长。
- 单位可选 `s`（秒）、`ms`（毫秒）、`us`（微秒），默认 `us`。
- 实际按住时长还会被「与下一次非 skip 按键间隔 × 0.8」截断，保证抬起早于下一次按下。

#### Custom Keymap
- 点按钮进入监听，状态框显示 `Listening... press keys, ESC to finish`。
- 依次按下你想要的键，右侧框实时显示键名。
- 按 `ESC` 结束：捕获非空则替换当前键位序列；为空则提示并保留原键位。
- 注意：自定义捕获不记录 Shift 需求，需要 Shift 的符号键不会自动补 Shift。

### 5. 支持的谱面特性

- **angleData**：数值角度数组，`999` 表示中旋。
- **pathData**：字符映射角度，`!` 表示中旋。
- **SetSpeed**：`speedType` 为 `Bpm` 时用 `beatsPerMinute`，为 `Multiplier`/`BpmMultiplier` 时用 `bpmMultiplier`。
- **Twirl**：翻转后续旋转方向。
- **MultiPlanet**：`TwoPlanets` / `ThreePlanets`；三球时角度减 60°。
- **Pause**：`duration × beat` 加到该段时长。
- **Hold**：`beat × 2 × duration` 加到该段时长；长按模式下整段长按。
- **Midspin**：用 `(prev→next)` 与 `(prev→mid)` 的角度差计算跨中旋的额外旋转。
- **AutoPlayTiles**：布尔状态切换。到达该 floor 的瞬间生效；`true` 打开、`false` 关闭。自动方块不按键、不占键位序号。若 auto 结束格同时是 Hold 开始格，短按/长按模式都跳过该 Hold 段。

### 6. 动作 floor 与中旋的映射

谱面里的 `floor` 是原始编号，中旋（`999` / `!`）不进入角度数组。程序用 `origPrefix` 记录「原始第 N 个元素之前有多少中旋」，把动作 floor 映射到压缩后的角度索引：

映射后 floor = 原 floor − origPrefix[原 floor]

映射后 floor < 1 或 > 角度数量时，动作被丢弃。打开编译宏 `ADOF_DEBUG_MAP` 可在 stderr 看到 Twirl 的映射过程。

### 7. 编译

依赖：
- Windows
- C++14 编译器（MSVC 或 MinGW）
- `nlohmann_json.hpp` v3.12.0（MIT，单头文件）

MSVC 示例：
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

MinGW 示例：
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. 调试日志怎么读

日志分三段：

- 头部：bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / keys 数 / planEvents 数。
- Blocks：每段一行角度/alpha/rev/pl/mid，一行 bpm/beat/segT/T 区间，一行 holdDur/pauseAdd/actions，一行 vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT。
- Plan Events：每个 INPUT 事件的时间、VK、flags、SHIFT/DOWN/UP、所属 keyIdx。

排查建议：

- 时间不对 → 看 segT、pauseAdd、holdDur、bpm；
- 按键少了/多了 → 看 skip、auto、holdAutoEnd；
- 键位不对 → 看 vk、keyIdx；
- 自动方块边界 → 看 auto= 与 skip= 是否在预期 block 上。

### 9. 已知限制

- 自定义键位捕获不记录 Shift 需求；默认键位走 VkKeyScanA，不受影响。
- 键位监听是 10ms 轮询 256 个 VK，极快连按可能漏捕；可改低级键盘钩子。
- 时间精度约 1ms，依赖 timeBeginPeriod(1) 与 sleep/yield 混合。
- 自定义键位捕获后 g_keymapShift 全置 false。
- AutoPlayTiles 的边界行为（auto 结束格 = Hold 开始格时跳过 Hold 段）是按需求定制的，不是通用游戏行为，换谱面时请先看日志确认。
- 中旋段仍会生成按键，时长按角度差计算；若谱面动作 floor 写法异常，映射后可能被丢弃。
- 执行中关窗口会置 g_stop 并 join 线程，不会卡死。
- log 空文件夹不是本程序生成的；本程序只使用 debug\。

### 10. 常见问题（FAQ）

Q1：列表里没有谱面？
用 Select Folder 选根目录，或 Select File 添加单个文件，再 Refresh。

Q2：Start 后没反应？
状态框应显示 Press SPACE to start，需要切到游戏按 SPACE。按 ESC 可中止。

Q3：按键整体偏早/偏晚？
执行中按 ←/→ 做 ±1ms 全局偏移；也可改 Pitch 或谱面 offset。

Q4：Hold 没按出来？
确认勾了 Enable Hold，且谱面该 floor 有 Hold 动作；看日志 holdDur 是否 > 0。

Q5：自动方块段还是按了键？
看日志 auto= 和 skip=；AutoPlayTiles 是状态切换，到达 floor 瞬间生效，不是计数累加。

Q6：日志在哪？
<exe 目录>\debug\YYYYMMDD_HHMMSS_debug.txt。Delete Debug 可清空。

Q7：自定义键位不生效？
监听时按 ESC 结束才会应用；空捕获会保留原键位。注意自定义不记录 Shift。

Q8：为什么有 log 空文件夹？
不是本程序生成的；本程序只建 debug\。可删除。

### 11. 许可证与第三方

本项目代码：MIT License，见根目录 LICENSE。

第三方 nlohmann_json.hpp：JSON for Modern C++ v3.12.0，MIT License，© 2013-2025 Niels Lohmann，https://github.com/nlohmann/json。文件顶部保留 SPDX 版权头，请勿删除。

谱面、音频、图片等游戏资源版权归原作者所有，本仓库不打包这些内容。

### 12. 贡献

欢迎提 Issue / PR。提交前请：

- 能按 README 编译通过；
- 不提交 debug\、*.exe、*.obj、.vs\ 等产物；
- 说明改动对应的谱面特性或边界情况。

---

## English

### 1. What is this tool

ADOFAI Macro is a Windows desktop program (Win32 GUI, single window). It:

1. Scans the folder you specify and lists all `.adofai` levels;
2. Parses angle data and action events in the level;
3. Computes the exact time of every key press according to BPM, speed changes, pauses, holds, twirls, multi-planet, midspins, and auto-play tiles;
4. After you press `SPACE`, uses `SendInput` to send keyboard events along the timeline to the current foreground window (i.e., the game).

It is not a memory hack and does not inject into the game process; it only simulates keyboard input. Please confirm that your use case complies with game and platform rules.

### 2. Interface overview

The window is about 660×720, fixed size. Controls:

- **Left list**: shows scanned `.adofai` relative paths; click to select. `backup.adofai` is always last; the rest are sorted lexicographically by lowercase filename.
- **Select Folder**: choose the scan root; recursively scans subdirectories.
- **Select File**: add a single `.adofai` file (deduplicated; non-`.adofai` ignored).
- **Refresh**: rescan with the current root.
- **Delete Debug**: clears all files under `debug\` (two confirmations, keeps subdirectories).
- **Start**: parses the selected level and enters the "wait for SPACE" state.
- **Pitch**: speed multiplier, 100 = original speed; ≤0 is forced back to 100.
- **Enable Hold**: whether to convert `Hold` actions into long presses.
- **Debug**: whether to write a debug log before starting.
- **HoldTime + s/ms/us**: hold duration for normal short presses, default 100 us.
- **Custom Keymap**: redefine the key sequence.
- **Status box**: shows `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / error messages.
- **Right key box**: shows the current key sequence (e.g. `Q 2 3 R O - = \ A X C [SPACE] ' , . L`).

### 3. Quick start (step by step)

1. Put `adofai_macro.exe` in any folder and run it.
2. The program automatically scans `.adofai` files under the exe directory. If none, click **Select Folder** to choose the game's level directory, or **Select File** to add a single file.
3. Click a level in the left list.
4. Adjust parameters as needed:
   - Overall speed up/slow down → change **Pitch**;
   - Level has `Hold` and you want automatic long presses → check **Enable Hold**;
   - Troubleshooting → check **Debug**;
   - Short press too short/long → change **HoldTime** and unit.
5. Click **Start**; the status box shows `Press SPACE to start`.
6. Switch to the game and press `SPACE` at the right moment; the macro starts executing.
7. During execution:
   - Press `ESC` to abort immediately;
   - Press `←` for global offset −1ms, `→` for +1ms (triggered once per press edge).
8. When done, the status box shows `Done, select next`, the list selection is cleared, and you can pick the next level.

### 4. Parameter details

#### Pitch (speed multiplier)
- 100 = original speed; 200 = double speed; 50 = half speed.
- Implementation: each segment duration `segT /= (pitch / 100)`.
- Only affects the macro's send timeline, not the game's own speed. To match in-game speed, keep both consistent.

#### Enable Hold (hold mode)
- Off: all keys are short presses, duration determined by `HoldTime`.
- On: floor segments with a `Hold` action become long presses ("press → release at segment end"); the preceding segment's key is skipped to avoid conflict.
- The hold press time is the segment start `T_before`, release time is the segment end `T` (including Hold extra beats and Pause).

#### Debug
- When checked, the log is written when you click Start (before waiting for SPACE).
- Log path: `<exe dir>\debug\YYYYMMDD_HHMMSS_debug.txt`; duplicates get `_1`, `_2`.
- Contents: header parameters, each block's angle/alpha/BPM/beat/segT/time range/action string/key/skip/auto/holdAutoEnd, and each planned input event's time/VK/flags/keyIdx.

#### HoldTime + unit
- Hold duration for normal short presses.
- Units: `s` (seconds), `ms` (milliseconds), `us` (microseconds); default `us`.
- The actual hold duration is also capped by "interval to next non-skip key × 0.8" to ensure release before the next press.

#### Custom Keymap
- Click the button to enter listening mode; status box shows `Listening... press keys, ESC to finish`.
- Press the keys you want in order; the right box shows key names in real time.
- Press `ESC` to finish: if the capture is non-empty, replace the current key sequence; if empty, show a prompt and keep the original keys.
- Note: custom capture does not record Shift requirements; symbol keys needing Shift will not automatically add Shift.

### 5. Supported level features

- **angleData**: numeric angle array; `999` means midspin.
- **pathData**: character-mapped angles; `!` means midspin.
- **SetSpeed**: when `speedType` is `Bpm`, use `beatsPerMinute`; when `Multiplier`/`BpmMultiplier`, use `bpmMultiplier`.
- **Twirl**: flips subsequent rotation direction.
- **MultiPlanet**: `TwoPlanets` / `ThreePlanets`; for three planets, subtract 60° from the angle.
- **Pause**: `duration × beat` added to the segment duration.
- **Hold**: `beat × 2 × duration` added to the segment duration; in hold mode the whole segment is a long press.
- **Midspin**: use the angle difference between `(prev→next)` and `(prev→mid)` to compute extra rotation across a midspin.
- **AutoPlayTiles**: boolean state toggle. Takes effect the moment that floor is reached; `true` turns on, `false` turns off. Auto tiles do not press keys and do not consume key indices. If the auto end tile is also a Hold start tile, the Hold segment is skipped in both short-press and hold modes.

### 6. Mapping of action floors and midspins

The `floor` in a level is the original index; midspins (`999` / `!`) do not enter the angle array. The program uses `origPrefix` to record "how many midspins precede the original N-th element" and maps action floors to compressed angle indices:

Mapped floor = original floor − origPrefix[original floor]

If the mapped floor < 1 or > the number of angles, the action is dropped. Define the compile macro `ADOF_DEBUG_MAP` to see Twirl mapping on stderr.

### 7. Build

Dependencies:
- Windows
- C++14 compiler (MSVC or MinGW)
- `nlohmann_json.hpp` v3.12.0 (MIT, single header)

MSVC example:
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

MinGW example:
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. How to read the debug log

The log has three sections:

- Header: bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / key count / planEvents count.
- Blocks: one line per segment for angle/alpha/rev/pl/mid, one line for bpm/beat/segT/T range, one line for holdDur/pauseAdd/actions, one line for vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT.
- Plan Events: each INPUT event's time, VK, flags, SHIFT/DOWN/UP, and keyIdx.

Troubleshooting tips:

- Wrong timing → check segT, pauseAdd, holdDur, bpm;
- Missing/extra keys → check skip, auto, holdAutoEnd;
- Wrong keys → check vk, keyIdx;
- Auto tile boundaries → check whether auto= and skip= are on the expected blocks.

### 9. Known limitations

- Custom key capture does not record Shift requirements; default keys use VkKeyScanA and are unaffected.
- Key listening polls 256 VKs every 10ms; very fast repeated presses may be missed; can be changed to a low-level keyboard hook.
- Timing precision is about 1ms, relying on timeBeginPeriod(1) with mixed sleep/yield.
- After custom key capture, g_keymapShift is all set to false.
- The AutoPlayTiles boundary behavior (skipping the Hold segment when the auto end tile = Hold start tile) is customized by request, not generic game behavior; check the log first when switching levels.
- Midspin segments still generate key presses, with duration computed from angle difference; if the level's action floor is written abnormally, it may be dropped after mapping.
- Closing the window during execution sets g_stop and joins the thread; it will not hang.
- The empty log folder is not generated by this program; this program only uses debug\.

### 10. FAQ

Q1: No levels in the list?
Use Select Folder to choose the root, or Select File to add a single file, then Refresh.

Q2: Nothing happens after Start?
The status box should show Press SPACE to start; switch to the game and press SPACE. Press ESC to abort.

Q3: Keys are consistently early/late?
During execution press ←/→ for ±1ms global offset; you can also change Pitch or the level's offset.

Q4: Hold not working?
Confirm Enable Hold is checked and the level's floor has a Hold action; check whether holdDur > 0 in the log.

Q5: Auto tile segments still press keys?
Check auto= and skip= in the log; AutoPlayTiles is a state toggle that takes effect the moment the floor is reached, not a count accumulator.

Q6: Where is the log?
<exe dir>\debug\YYYYMMDD_HHMMSS_debug.txt. Delete Debug clears it.

Q7: Custom keymap not working?
It only applies when you press ESC to finish listening; an empty capture keeps the original keys. Note custom capture does not record Shift.

Q8: Why is there an empty log folder?
It is not generated by this program; this program only creates debug\. You can delete it.

### 11. License and third party

This project's code: MIT License, see LICENSE in the root directory.

Third-party nlohmann_json.hpp: JSON for Modern C++ v3.12.0, MIT License, © 2013-2025 Niels Lohmann, https://github.com/nlohmann/json. Keep the SPDX copyright header at the top of the file; do not remove it.

Game assets such as levels, audio, and images are copyrighted by their original authors; this repository does not bundle them.

### 12. Contributing

Issues / PRs welcome. Before submitting:

- Must compile per the README;
- Do not commit debug\, *.exe, *.obj, .vs\, etc.;
- Explain which level feature or edge case the change addresses.

---

## Español

### 1. Qué es esta herramienta

ADOFAI Macro es un programa de escritorio para Windows (GUI Win32, ventana única). Hace lo siguiente:

1. Escanea la carpeta que especifiques y lista todos los niveles `.adofai`;
2. Analiza los datos de ángulo y los eventos de acción del nivel;
3. Calcula el tiempo exacto de cada pulsación según BPM, cambios de velocidad, pausas, hold, twirl, multi-planeta, midspin y bloques de reproducción automática;
4. Después de que pulses `SPACE`, usa `SendInput` para enviar eventos de teclado a lo largo de la línea de tiempo a la ventana en primer plano (es decir, el juego).

No es un cheat de memoria ni inyecta en el proceso del juego; solo simula entrada de teclado. Verifica que tu uso cumpla con las reglas del juego y de la plataforma.

### 2. Vista general de la interfaz

La ventana mide aproximadamente 660×720, tamaño fijo. Controles:

- **Lista izquierda**: muestra las rutas relativas de los `.adofai` escaneados; haz clic para seleccionar. `backup.adofai` siempre va al final; el resto se ordena lexicográficamente por nombre en minúsculas.
- **Select Folder**: elige la raíz de escaneo; escanea subdirectorios recursivamente.
- **Select File**: añade un solo archivo `.adofai` (sin duplicados; se ignoran los que no son `.adofai`).
- **Refresh**: vuelve a escanear con la raíz actual.
- **Delete Debug**: borra todos los archivos de `debug\` (dos confirmaciones, conserva subdirectorios).
- **Start**: analiza el nivel seleccionado y entra en el estado "esperando SPACE".
- **Pitch**: multiplicador de velocidad, 100 = velocidad original; ≤0 se fuerza a 100.
- **Enable Hold**: si convierte las acciones `Hold` en pulsaciones largas.
- **Debug**: si escribe un registro de depuración antes de empezar.
- **HoldTime + s/ms/us**: duración de la pulsación para pulsaciones cortas normales, por defecto 100 us.
- **Custom Keymap**: redefine la secuencia de teclas.
- **Cuadro de estado**: muestra `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / mensajes de error.
- **Cuadro de teclas derecho**: muestra la secuencia de teclas actual (p. ej. `Q 2 3 R O - = \ A X C [SPACE] ' , . L`).

### 3. Inicio rápido (paso a paso)

1. Coloca `adofai_macro.exe` en cualquier carpeta y ejecútalo.
2. El programa escanea automáticamente los `.adofai` del directorio del exe. Si no hay, haz clic en **Select Folder** para elegir el directorio de niveles del juego, o **Select File** para añadir un archivo.
3. Haz clic en un nivel de la lista izquierda.
4. Ajusta los parámetros según necesites:
   - Acelerar/ralentizar en general → cambia **Pitch**;
   - El nivel tiene `Hold` y quieres pulsaciones largas automáticas → marca **Enable Hold**;
   - Para depurar → marca **Debug**;
   - Pulsación corta demasiado corta/larga → cambia **HoldTime** y la unidad.
5. Haz clic en **Start**; el cuadro de estado muestra `Press SPACE to start`.
6. Cambia al juego y pulsa `SPACE` en el momento adecuado; el macro empieza a ejecutarse.
7. Durante la ejecución:
   - Pulsa `ESC` para abortar de inmediato;
   - Pulsa `←` para desplazamiento global −1ms, `→` para +1ms (se activa una vez por flanco de pulsación).
8. Al terminar, el cuadro de estado muestra `Done, select next`, se limpia la selección de la lista y puedes elegir el siguiente nivel.

### 4. Detalles de los parámetros

#### Pitch (multiplicador de velocidad)
- 100 = velocidad original; 200 = doble velocidad; 50 = mitad de velocidad.
- Implementación: duración de cada segmento `segT /= (pitch / 100)`.
- Solo afecta a la línea de tiempo de envío del macro, no a la velocidad del juego. Para coincidir con la velocidad del juego, mantén ambas consistentes.

#### Enable Hold (modo hold)
- Desactivado: todas las teclas son pulsaciones cortas, duración determinada por `HoldTime`.
- Activado: los segmentos de piso con acción `Hold` se convierten en pulsaciones largas ("pulsar → soltar al final del segmento"); se omite la tecla del segmento anterior para evitar conflictos.
- El momento de pulsación del hold es el inicio del segmento `T_before`, y el de soltado es el final `T` (incluyendo los beats extra de Hold y Pause).

#### Debug
- Si está marcado, el registro se escribe al hacer clic en Start (antes de esperar SPACE).
- Ruta del registro: `<dir del exe>\debug\YYYYMMDD_HHMMSS_debug.txt`; los duplicados reciben `_1`, `_2`.
- Contenido: parámetros de cabecera, ángulo/alpha/BPM/beat/segT/rango de tiempo/cadena de acciones/tecla/skip/auto/holdAutoEnd de cada bloque, y tiempo/VK/flags/keyIdx de cada evento de entrada planificado.

#### HoldTime + unidad
- Duración de pulsación para pulsaciones cortas normales.
- Unidades: `s` (segundos), `ms` (milisegundos), `us` (microsegundos); por defecto `us`.
- La duración real de pulsación también se limita por "intervalo hasta la siguiente tecla no omitida × 0.8" para garantizar que se suelte antes de la siguiente pulsación.

#### Custom Keymap
- Haz clic en el botón para entrar en modo escucha; el cuadro de estado muestra `Listening... press keys, ESC to finish`.
- Pulsa las teclas que quieras en orden; el cuadro derecho muestra los nombres en tiempo real.
- Pulsa `ESC` para terminar: si la captura no está vacía, reemplaza la secuencia actual; si está vacía, muestra un aviso y conserva las teclas originales.
- Nota: la captura personalizada no registra la necesidad de Shift; las teclas de símbolo que requieren Shift no añadirán Shift automáticamente.

### 5. Características de nivel admitidas

- **angleData**: matriz numérica de ángulos; `999` significa midspin.
- **pathData**: ángulos mapeados por caracteres; `!` significa midspin.
- **SetSpeed**: cuando `speedType` es `Bpm`, usa `beatsPerMinute`; cuando es `Multiplier`/`BpmMultiplier`, usa `bpmMultiplier`.
- **Twirl**: invierte la dirección de rotación posterior.
- **MultiPlanet**: `TwoPlanets` / `ThreePlanets`; con tres planetas, resta 60° al ángulo.
- **Pause**: `duration × beat` se suma a la duración del segmento.
- **Hold**: `beat × 2 × duration` se suma a la duración del segmento; en modo hold todo el segmento es una pulsación larga.
- **Midspin**: usa la diferencia de ángulo entre `(prev→next)` y `(prev→mid)` para calcular la rotación extra a través de un midspin.
- **AutoPlayTiles**: conmutador de estado booleano. Surte efecto en el instante en que se alcanza ese piso; `true` activa, `false` desactiva. Los bloques automáticos no pulsan teclas ni consumen índices de tecla. Si el bloque final automático también es un bloque inicial de Hold, el segmento Hold se omite tanto en modo corto como en modo hold.

### 6. Mapeo de pisos de acción y midspins

El `floor` del nivel es el índice original; los midspins (`999` / `!`) no entran en la matriz de ángulos. El programa usa `origPrefix` para registrar "cuántos midspins preceden al elemento original N" y mapea los pisos de acción a índices de ángulo comprimidos:

Piso mapeado = piso original − origPrefix[piso original]

Si el piso mapeado < 1 o > el número de ángulos, la acción se descarta. Define la macro de compilación `ADOF_DEBUG_MAP` para ver el mapeo de Twirl en stderr.

### 7. Compilación

Dependencias:
- Windows
- Compilador C++14 (MSVC o MinGW)
- `nlohmann_json.hpp` v3.12.0 (MIT, encabezado único)

Ejemplo MSVC:
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

Ejemplo MinGW:
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. Cómo leer el registro de depuración

El registro tiene tres secciones:

- Cabecera: bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / número de keys / número de planEvents.
- Blocks: una línea por segmento para angle/alpha/rev/pl/mid, una línea para el rango bpm/beat/segT/T, una línea para holdDur/pauseAdd/actions, una línea para vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT.
- Plan Events: tiempo, VK, flags, SHIFT/DOWN/UP y keyIdx de cada evento INPUT.

Consejos de depuración:

- Tiempo incorrecto → revisa segT, pauseAdd, holdDur, bpm;
- Faltan/son extra teclas → revisa skip, auto, holdAutoEnd;
- Teclas incorrectas → revisa vk, keyIdx;
- Límites de bloques automáticos → revisa si auto= y skip= están en los bloques esperados.

### 9. Limitaciones conocidas

- La captura personalizada de teclas no registra la necesidad de Shift; las teclas predeterminadas usan VkKeyScanA y no se ven afectadas.
- La escucha de teclas sondea 256 VK cada 10ms; pulsaciones muy rápidas pueden perderse; se puede cambiar a un hook de teclado de bajo nivel.
- La precisión temporal es de unos 1ms, dependiendo de timeBeginPeriod(1) con sleep/yield mixto.
- Tras la captura personalizada de teclas, g_keymapShift se pone todo en false.
- El comportamiento límite de AutoPlayTiles (omitir el segmento Hold cuando el bloque final automático = bloque inicial de Hold) es personalizado según requisito, no comportamiento genérico del juego; revisa el registro primero al cambiar de nivel.
- Los segmentos midspin siguen generando pulsaciones, con duración calculada por la diferencia de ángulo; si el floor de acción del nivel está escrito de forma anómala, puede descartarse tras el mapeo.
- Cerrar la ventana durante la ejecución establece g_stop y hace join del hilo; no se cuelga.
- La carpeta log vacía no la genera este programa; este programa solo usa debug\.

### 10. Preguntas frecuentes (FAQ)

Q1: ¿No hay niveles en la lista?
Usa Select Folder para elegir la raíz, o Select File para añadir un archivo, y luego Refresh.

Q2: ¿No pasa nada tras Start?
El cuadro de estado debe mostrar Press SPACE to start; cambia al juego y pulsa SPACE. Pulsa ESC para abortar.

Q3: ¿Las teclas van sistemáticamente antes/después?
Durante la ejecución pulsa ←/→ para un desplazamiento global de ±1ms; también puedes cambiar Pitch o el offset del nivel.

Q4: ¿No funciona el Hold?
Confirma que Enable Hold está marcado y que el piso del nivel tiene acción Hold; revisa si holdDur > 0 en el registro.

Q5: ¿Los segmentos automáticos siguen pulsando teclas?
Revisa auto= y skip= en el registro; AutoPlayTiles es un conmutador de estado que surte efecto en el instante en que se alcanza el piso, no un acumulador de conteo.

Q6: ¿Dónde está el registro?
<dir del exe>\debug\YYYYMMDD_HHMMSS_debug.txt. Delete Debug lo borra.

Q7: ¿El keymap personalizado no funciona?
Solo se aplica al pulsar ESC para terminar la escucha; una captura vacía conserva las teclas originales. Nota que la captura personalizada no registra Shift.

Q8: ¿Por qué hay una carpeta log vacía?
No la genera este programa; este programa solo crea debug\. Puedes eliminarla.

### 11. Licencia y terceros

Código de este proyecto: MIT License, ver LICENSE en la raíz.

nlohmann_json.hpp de terceros: JSON for Modern C++ v3.12.0, MIT License, © 2013-2025 Niels Lohmann, https://github.com/nlohmann/json. Conserva el encabezado de copyright SPDX en la parte superior del archivo; no lo elimines.

Los recursos del juego (niveles, audio, imágenes, etc.) son propiedad de sus autores originales; este repositorio no los incluye.

### 12. Contribuir

Se aceptan Issues / PRs. Antes de enviar:

- Debe compilar según el README;
- No incluyas debug\, *.exe, *.obj, .vs\, etc.;
- Explica qué característica de nivel o caso límite aborda el cambio.

---

## हिन्दी

### 1. यह टूल क्या है

ADOFAI Macro एक Windows डेस्कटॉप प्रोग्राम है (Win32 GUI, एकल विंडो)। यह:

1. आपके बताए फ़ोल्डर को स्कैन करके सभी `.adofai` लेवल की सूची बनाता है;
2. लेवल में मौजूद एंगल डेटा और एक्शन इवेंट को पार्स करता है;
3. BPM, गति परिवर्तन, पॉज़, होल्ड, ट्वर्ल, मल्टी-प्लैनेट, मिडस्पिन और ऑटो-प्ले टाइल के नियमों के अनुसार हर कुंजी दबाव का सटीक समय निकालता है;
4. आपके `SPACE` दबाने के बाद `SendInput` से समयरेखा के अनुसार कीबोर्ड इवेंट वर्तमान फ़ोरग्राउंड विंडो (यानी गेम) को भेजता है।

यह मेमोरी हैक नहीं है और गेम प्रोसेस में इंजेक्ट नहीं करता; यह केवल कीबोर्ड इनपुट सिम्युलेट करता है। कृपया पुष्टि करें कि आपका उपयोग गेम और प्लेटफ़ॉर्म के नियमों के अनुरूप है।

### 2. इंटरफ़ेस का अवलोकन

विंडो लगभग 660×720, निश्चित आकार। नियंत्रण:

- **बायाँ सूची**: स्कैन किए गए `.adofai` सापेक्ष पथ दिखाती है; क्लिक करके चुनें। `backup.adofai` हमेशा अंत में; बाकी लोअरकेस फ़ाइलनाम के अनुसार शब्दकोश क्रम में।
- **Select Folder**: स्कैन रूट चुनें; उपफ़ोल्डर पुनरावर्ती रूप से स्कैन करता है।
- **Select File**: एक `.adofai` फ़ाइल जोड़ें (डुप्लिकेट हटाए जाते हैं; गैर-`.adofai` अनदेखा)।
- **Refresh**: वर्तमान रूट से फिर स्कैन करें।
- **Delete Debug**: `debug\` के सभी फ़ाइलें साफ़ करें (दो पुष्टि, उपफ़ोल्डर बने रहते हैं)।
- **Start**: चयनित लेवल पार्स करके "SPACE की प्रतीक्षा" स्थिति में जाता है।
- **Pitch**: गति गुणक, 100 = मूल गति; ≤0 को 100 पर बाध्य किया जाता है।
- **Enable Hold**: क्या `Hold` एक्शन को लंबे दबाव में बदलना है।
- **Debug**: शुरू करने से पहले डिबग लॉग लिखना है या नहीं।
- **HoldTime + s/ms/us**: सामान्य छोटे दबाव की अवधि, डिफ़ॉल्ट 100 us।
- **Custom Keymap**: कुंजी अनुक्रम पुनः परिभाषित करें।
- **स्थिति बॉक्स**: `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / त्रुटि संदेश दिखाता है।
- **दायाँ कुंजी बॉक्स**: वर्तमान कुंजी अनुक्रम दिखाता है (जैसे `Q 2 3 R O - = \ A X C [SPACE] ' , . L`)।

### 3. त्वरित शुरुआत (चरण-दर-चरण)

1. `adofai_macro.exe` को किसी भी फ़ोल्डर में रखें और चलाएँ।
2. प्रोग्राम exe निर्देशिका के `.adofai` स्वतः स्कैन करता है। न हों तो **Select Folder** से गेम की लेवल निर्देशिका चुनें, या **Select File** से एक फ़ाइल जोड़ें।
3. बाईं सूची में एक लेवल पर क्लिक करें।
4. आवश्यकतानुसार पैरामीटर समायोजित करें:
   - समग्र रूप से तेज़/धीमा → **Pitch** बदलें;
   - लेवल में `Hold` है और स्वचालित लंबा दबाव चाहिए → **Enable Hold** चुनें;
   - समस्या निवारण → **Debug** चुनें;
   - छोटा दबाव बहुत छोटा/लंबा → **HoldTime** और इकाई बदलें।
5. **Start** पर क्लिक करें; स्थिति बॉक्स `Press SPACE to start` दिखाता है।
6. गेम पर जाएँ और सही समय पर `SPACE` दबाएँ; मैक्रो चलना शुरू होता है।
7. निष्पादन के दौरान:
   - `ESC` दबाकर तुरंत रोकें;
   - `←` से वैश्विक ऑफ़सेट −1ms, `→` से +1ms (प्रत्येक दबाव किनारे पर एक बार)।
8. समाप्त होने पर स्थिति बॉक्स `Done, select next` दिखाता है, सूची चयन साफ़ हो जाता है, अगला लेवल चुन सकते हैं।

### 4. पैरामीटर विवरण

#### Pitch (गति गुणक)
- 100 = मूल गति; 200 = दोगुनी गति; 50 = आधी गति।
- कार्यान्वयन: प्रत्येक खंड अवधि `segT /= (pitch / 100)`।
- केवल मैक्रो की भेजने की समयरेखा को प्रभावित करता है, गेम की गति को नहीं। गेम की गति से मेल कराने के लिए दोनों को समान रखें।

#### Enable Hold (होल्ड मोड)
- बंद: सभी कुंजियाँ छोटे दबाव हैं, अवधि `HoldTime` से तय होती है।
- चालू: `Hold` एक्शन वाले फ़्लोर खंड लंबे दबाव बन जाते हैं ("दबाएँ → खंड के अंत में छोड़ें"); टकराव से बचने के लिए पिछले खंड की कुंजी छोड़ दी जाती है।
- होल्ड का दबाव समय खंड प्रारंभ `T_before` है, छोड़ने का समय खंड अंत `T` (Hold के अतिरिक्त बीट और Pause सहित)।

#### Debug
- चुनने पर Start क्लिक करते ही (SPACE की प्रतीक्षा से पहले) लॉग लिखा जाता है।
- लॉग पथ: `<exe dir>\debug\YYYYMMDD_HHMMSS_debug.txt`; डुप्लिकेट पर `_1`, `_2` जुड़ता है।
- सामग्री: हेडर पैरामीटर, प्रत्येक ब्लॉक का angle/alpha/BPM/beat/segT/समय सीमा/एक्शन स्ट्रिंग/कुंजी/skip/auto/holdAutoEnd, और प्रत्येक नियोजित इनपुट इवेंट का समय/VK/flags/keyIdx।

#### HoldTime + इकाई
- सामान्य छोटे दबाव की अवधि।
- इकाइयाँ: `s` (सेकंड), `ms` (मिलीसेकंड), `us` (माइक्रोसेकंड); डिफ़ॉल्ट `us`।
- वास्तविक दबाव अवधि "अगली नॉन-skip कुंजी तक अंतराल × 0.8" से भी सीमित होती है, ताकि अगले दबाव से पहले छोड़ा जा सके।

#### Custom Keymap
- बटन पर क्लिक करके सुनने के मोड में जाएँ; स्थिति बॉक्स `Listening... press keys, ESC to finish` दिखाता है।
- इच्छित कुंजियाँ क्रम से दबाएँ; दायाँ बॉक्स वास्तविक समय में कुंजी नाम दिखाता है।
- `ESC` दबाकर समाप्त करें: कैप्चर खाली न हो तो वर्तमान अनुक्रम बदल दिया जाता है; खाली हो तो संकेत दिखाकर मूल कुंजियाँ बनी रहती हैं।
- ध्यान: कस्टम कैप्चर Shift आवश्यकता दर्ज नहीं करता; Shift चाहने वाली सिंबल कुंजियों में Shift स्वतः नहीं जुड़ेगा।

### 5. समर्थित लेवल सुविधाएँ

- **angleData**: संख्यात्मक कोण सरणी; `999` का अर्थ मिडस्पिन।
- **pathData**: वर्ण-मैपित कोण; `!` का अर्थ मिडस्पिन।
- **SetSpeed**: `speedType` `Bpm` हो तो `beatsPerMinute`, `Multiplier`/`BpmMultiplier` हो तो `bpmMultiplier`।
- **Twirl**: आगे की घूर्णन दिशा पलटता है।
- **MultiPlanet**: `TwoPlanets` / `ThreePlanets`; तीन ग्रहों पर कोण से 60° घटाएँ।
- **Pause**: `duration × beat` खंड अवधि में जुड़ता है।
- **Hold**: `beat × 2 × duration` खंड अवधि में जुड़ता है; होल्ड मोड में पूरा खंड लंबा दबाव।
- **Midspin**: `(prev→next)` और `(prev→mid)` के कोण अंतर से मिडस्पिन पार करने की अतिरिक्त घूर्णन गणना।
- **AutoPlayTiles**: बूलियन स्थिति टॉगल। उस फ़्लोर पर पहुँचते ही प्रभावी; `true` चालू, `false` बंद। ऑटो टाइल कुंजी नहीं दबाते और कुंजी अनुक्रमांक नहीं लेते। यदि ऑटो अंत टाइल Hold प्रारंभ टाइल भी हो, तो छोटे/होल्ड दोनों मोड में वह Hold खंड छोड़ दिया जाता है।

### 6. एक्शन floor और मिडस्पिन का मैपिंग

लेवल में `floor` मूल क्रमांक है; मिडस्पिन (`999` / `!`) कोण सरणी में नहीं आते। प्रोग्राम `origPrefix` से "मूल N-वें तत्व से पहले कितने मिडस्पिन हैं" दर्ज करता है और एक्शन floor को संपीड़ित कोण सूचकांक में मैप करता है:

मैप किया floor = मूल floor − origPrefix[मूल floor]

मैप किया floor < 1 या कोणों की संख्या से अधिक हो तो एक्शन छोड़ दिया जाता है। कंपाइल मैक्रो `ADOF_DEBUG_MAP` चालू करके stderr पर Twirl मैपिंग देख सकते हैं।

### 7. कंपाइल

निर्भरताएँ:
- Windows
- C++14 कंपाइलर (MSVC या MinGW)
- `nlohmann_json.hpp` v3.12.0 (MIT, एकल हेडर)

MSVC उदाहरण:
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

MinGW उदाहरण:
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. डिबग लॉग कैसे पढ़ें

लॉग तीन भागों में है:

- हेडर: bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / keys संख्या / planEvents संख्या।
- Blocks: प्रत्येक खंड के लिए angle/alpha/rev/pl/mid की एक पंक्ति, bpm/beat/segT/T सीमा की एक पंक्ति, holdDur/pauseAdd/actions की एक पंक्ति, vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT की एक पंक्ति।
- Plan Events: प्रत्येक INPUT इवेंट का समय, VK, flags, SHIFT/DOWN/UP, keyIdx।

समस्या निवारण सुझाव:

- समय गलत → segT, pauseAdd, holdDur, bpm देखें;
- कुंजियाँ कम/अधिक → skip, auto, holdAutoEnd देखें;
- कुंजी गलत → vk, keyIdx देखें;
- ऑटो टाइल सीमा → देखें auto= और skip= अपेक्षित ब्लॉक पर हैं या नहीं।

### 9. ज्ञात सीमाएँ

- कस्टम कुंजी कैप्चर Shift आवश्यकता दर्ज नहीं करता; डिफ़ॉल्ट कुंजियाँ VkKeyScanA का उपयोग करती हैं, प्रभावित नहीं।
- कुंजी सुनना हर 10ms में 256 VK पोल करता है; बहुत तेज़ दबाव छूट सकते हैं; लो-लेवल कीबोर्ड हुक से बदल सकते हैं।
- समय परिशुद्धता लगभग 1ms, timeBeginPeriod(1) और sleep/yield मिश्रण पर निर्भर।
- कस्टम कुंजी कैप्चर के बाद g_keymapShift सभी false हो जाते हैं।
- AutoPlayTiles की सीमा व्यवहार (ऑटो अंत टाइल = Hold प्रारंभ टाइल हो तो Hold खंड छोड़ना) आवश्यकतानुसार अनुकूलित है, सामान्य गेम व्यवहार नहीं; लेवल बदलते समय पहले लॉग देखें।
- मिडस्पिन खंड भी कुंजी दबाव उत्पन्न करते हैं, अवधि कोण अंतर से गणना; यदि लेवल का एक्शन floor असामान्य हो तो मैपिंग के बाद छूट सकता है।
- निष्पादन के दौरान विंडो बंद करने पर g_stop सेट होता है और थ्रेड join होता है; हैंग नहीं होगा।
- खाली log फ़ोल्डर इस प्रोग्राम ने नहीं बनाया; यह प्रोग्राम केवल debug\ उपयोग करता है।

### 10. सामान्य प्रश्न (FAQ)

Q1: सूची में लेवल नहीं हैं?
Select Folder से रूट चुनें, या Select File से एक फ़ाइल जोड़ें, फिर Refresh करें।

Q2: Start के बाद कुछ नहीं होता?
स्थिति बॉक्स Press SPACE to start दिखाना चाहिए; गेम पर जाकर SPACE दबाएँ। ESC से रोकें।

Q3: कुंजियाँ लगातार जल्दी/देर से?
निष्पादन के दौरान ←/→ से ±1ms वैश्विक ऑफ़सेट करें; Pitch या लेवल offset भी बदल सकते हैं।

Q4: Hold काम नहीं कर रहा?
पुष्टि करें Enable Hold चुना है और लेवल के उस floor में Hold एक्शन है; लॉग में holdDur > 0 देखें।

Q5: ऑटो टाइल खंड में फिर भी कुंजी दबती है?
लॉग में auto= और skip= देखें; AutoPlayTiles स्थिति टॉगल है जो floor पर पहुँचते ही प्रभावी होता है, गिनती संचय नहीं।

Q6: लॉग कहाँ है?
<exe dir>\debug\YYYYMMDD_HHMMSS_debug.txt। Delete Debug साफ़ करता है।

Q7: कस्टम keymap काम नहीं कर रहा?
सुनना समाप्त करने के लिए ESC दबाने पर ही लागू होता है; खाली कैप्चर मूल कुंजियाँ रखता है। ध्यान दें कस्टम Shift दर्ज नहीं करता।

Q8: खाली log फ़ोल्डर क्यों है?
यह इस प्रोग्राम ने नहीं बनाया; यह प्रोग्राम केवल debug\ बनाता है। हटा सकते हैं।

### 11. लाइसेंस और तृतीय पक्ष

इस परियोजना का कोड: MIT License, रूट में LICENSE देखें।

तृतीय-पक्ष nlohmann_json.hpp: JSON for Modern C++ v3.12.0, MIT License, © 2013-2025 Niels Lohmann, https://github.com/nlohmann/json. फ़ाइल के शीर्ष पर SPDX कॉपीराइट हेडर बनाए रखें, हटाएँ नहीं।

लेवल, ऑडियो, चित्र आदि गेम संसाधनों के कॉपीराइट मूल लेखकों के हैं; यह रिपॉज़िटरी उन्हें बंडल नहीं करती।

### 12. योगदान

Issue / PR का स्वागत है। सबमिट करने से पहले:

- README के अनुसार कंपाइल होना चाहिए;
- debug\、*.exe、*.obj、.vs\ आदि आउटपुट सबमिट न करें;
- बताएँ कि परिवर्तन किस लेवल सुविधा या सीमा स्थिति से संबंधित है।

---

## العربية

### 1. ما هي هذه الأداة

ADOFAI Macro هو برنامج سطح مكتب لنظام Windows (واجهة Win32 GUI، نافذة واحدة). يقوم بما يلي:

1. يفحص المجلد الذي تحدده ويسرد جميع مستويات `.adofai`;
2. يحلل بيانات الزوايا وأحداث الإجراءات في المستوى;
3. يحسب الوقت الدقيق لكل ضغطة مفتاح وفقًا لـ BPM وتغييرات السرعة والإيقاف المؤقت والضغط المطوّل والدوران والكواكب المتعددة والدوران الأوسط وبلاطات التشغيل التلقائي;
4. بعد أن تضغط `SPACE`، يستخدم `SendInput` لإرسال أحداث لوحة المفاتيح على طول الخط الزمني إلى النافذة الأمامية الحالية (أي اللعبة).

إنه ليس غشًا للذاكرة ولا يحقن في عملية اللعبة؛ إنه يحاكي إدخال لوحة المفاتيح فقط. يرجى التأكد من أن استخدامك يتوافق مع قواعد اللعبة والمنصة.

### 2. نظرة عامة على الواجهة

حجم النافذة حوالي 660×720، ثابت. العناصر:

- **القائمة اليسرى**: تعرض مسارات `.adofai` النسبية المفحوصة؛ انقر للاختيار. `backup.adofai` دائمًا في الأخير؛ والباقي مرتب معجميًا حسب اسم الملف بأحرف صغيرة.
- **Select Folder**: اختر جذر الفحص؛ يفحص المجلدات الفرعية بشكل متكرر.
- **Select File**: أضف ملف `.adofai` واحدًا (مع إزالة التكرار؛ يتم تجاهل غير `.adofai`).
- **Refresh**: أعد الفحص باستخدام الجذر الحالي.
- **Delete Debug**: امسح جميع الملفات تحت `debug\` (تأكيدان، مع الاحتفاظ بالمجلدات الفرعية).
- **Start**: يحلل المستوى المحدد ويدخل حالة "انتظار SPACE".
- **Pitch**: مضاعف السرعة، 100 = السرعة الأصلية؛ ≤0 يُجبر على 100.
- **Enable Hold**: هل يحول إجراءات `Hold` إلى ضغط مطوّل.
- **Debug**: هل يكتب سجل تصحيح قبل البدء.
- **HoldTime + s/ms/us**: مدة الضغط للضغطات القصيرة العادية، الافتراضي 100 us.
- **Custom Keymap**: أعد تعريف تسلسل المفاتيح.
- **مربع الحالة**: يعرض `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / رسائل الخطأ.
- **مربع المفاتيح الأيمن**: يعرض تسلسل المفاتيح الحالي (مثل `Q 2 3 R O - = \ A X C [SPACE] ' , . L`).

### 3. البدء السريع (خطوة بخطوة)

1. ضع `adofai_macro.exe` في أي مجلد وشغّله.
2. يفحص البرنامج تلقائيًا ملفات `.adofai` في مجلد exe. إن لم توجد، انقر **Select Folder** لاختيار مجلد مستويات اللعبة، أو **Select File** لإضافة ملف واحد.
3. انقر على مستوى في القائمة اليسرى.
4. اضبط المعلمات حسب الحاجة:
   - تسريع/إبطاء عام → غيّر **Pitch**;
   - المستوى يحتوي `Hold` وتريد ضغطًا مطوّلًا تلقائيًا → حدد **Enable Hold**;
   - لاستكشاف الأخطاء → حدد **Debug**;
   - الضغط القصير قصير/طويل جدًا → غيّر **HoldTime** والوحدة.
5. انقر **Start**؛ يعرض مربع الحالة `Press SPACE to start`.
6. انتقل إلى اللعبة واضغط `SPACE` في اللحظة المناسبة؛ يبدأ الماكرو في التنفيذ.
7. أثناء التنفيذ:
   - اضغط `ESC` للإيقاف فورًا;
   - اضغط `←` لإزاحة عامة −1ms، و`→` لـ +1ms (تُفعّل مرة واحدة لكل حافة ضغط).
8. عند الانتهاء، يعرض مربع الحالة `Done, select next`، ويُمسح اختيار القائمة، ويمكنك اختيار المستوى التالي.

### 4. تفاصيل المعلمات

#### Pitch (مضاعف السرعة)
- 100 = السرعة الأصلية؛ 200 = ضعف السرعة؛ 50 = نصف السرعة.
- التنفيذ: مدة كل مقطع `segT /= (pitch / 100)`.
- يؤثر فقط على الخط الزمني لإرسال الماكرو، وليس على سرعة اللعبة نفسها. لمطابقة سرعة اللعبة، اجعل الاثنين متسقين.

#### Enable Hold (وضع الضغط المطوّل)
- مغلق: جميع المفاتيح ضغطات قصيرة، المدة يحددها `HoldTime`.
- مفتوح: مقاطع الأرضية ذات إجراء `Hold` تصبح ضغطات مطوّلة ("اضغط → أفلت عند نهاية المقطع")؛ يتم تخطي مفتاح المقطع السابق لتجنب التعارض.
- لحظة الضغط المطوّل هي بداية المقطع `T_before`، ولحظة الإفلات هي نهاية المقطع `T` (بما في ذلك نبضات Hold الإضافية و Pause).

#### Debug
- عند التحديد، يُكتب السجل عند النقر على Start (قبل انتظار SPACE).
- مسار السجل: `<exe dir>\debug\YYYYMMDD_HHMMSS_debug.txt`؛ الملفات المكررة تحصل على `_1`، `_2`.
- المحتوى: معلمات الرأس، لكل كتلة angle/alpha/BPM/beat/segT/نطاق الوقت/سلسلة الإجراءات/المفتاح/skip/auto/holdAutoEnd، ولكل حدث إدخال مخطط الوقت/VK/flags/keyIdx.

#### HoldTime + الوحدة
- مدة الضغط للضغطات القصيرة العادية.
- الوحدات: `s` (ثوانٍ)، `ms` (مللي ثانية)، `us` (ميكرو ثانية)؛ الافتراضي `us`.
- مدة الضغط الفعلية تُحد أيضًا بـ "الفاصل حتى المفتاح التالي غير المتخطى × 0.8" لضمان الإفلات قبل الضغط التالي.

#### Custom Keymap
- انقر الزر للدخول في وضع الاستماع؛ يعرض مربع الحالة `Listening... press keys, ESC to finish`.
- اضغط المفاتيح المطلوبة بالترتيب؛ يعرض المربع الأيمن أسماء المفاتيح في الوقت الفعلي.
- اضغط `ESC` للإنهاء: إذا كان الالتقاط غير فارغ، استبدل تسلسل المفاتيح الحالي؛ إذا كان فارغًا، اعرض رسالة واحتفظ بالمفاتيح الأصلية.
- ملاحظة: الالتقاط المخصص لا يسجل متطلبات Shift؛ مفاتيح الرموز التي تحتاج Shift لن تضيف Shift تلقائيًا.

### 5. ميزات المستوى المدعومة

- **angleData**: مصفوفة زوايا رقمية؛ `999` تعني دوران أوسط.
- **pathData**: زوايا معيّنة بالأحرف؛ `!` تعني دوران أوسط.
- **SetSpeed**: عندما يكون `speedType` هو `Bpm`، استخدم `beatsPerMinute`؛ وعندما يكون `Multiplier`/`BpmMultiplier`، استخدم `bpmMultiplier`.
- **Twirl**: يعكس اتجاه الدوران اللاحق.
- **MultiPlanet**: `TwoPlanets` / `ThreePlanets`؛ مع ثلاثة كواكب، اطرح 60° من الزاوية.
- **Pause**: `duration × beat` يُضاف إلى مدة المقطع.
- **Hold**: `beat × 2 × duration` يُضاف إلى مدة المقطع؛ في وضع الضغط المطوّل يكون المقطع كله ضغطًا مطوّلًا.
- **Midspin**: استخدم فرق الزاوية بين `(prev→next)` و`(prev→mid)` لحساب الدوران الإضافي عبر الدوران الأوسط.
- **AutoPlayTiles**: تبديل حالة منطقي. يسري مفعوله لحظة الوصول إلى تلك الأرضية؛ `true` تشغيل، `false` إيقاف. البلاطات التلقائية لا تضغط مفاتيح ولا تستهلك أرقام المفاتيح. إذا كانت بلاطة نهاية auto هي أيضًا بلاطة بداية Hold، يتم تخطي مقطع Hold في وضعي الضغط القصير والضغط المطوّل.

### 6. تعيين أرضيات الإجراءات والدوران الأوسط

`floor` في المستوى هو الفهرس الأصلي؛ الدوران الأوسط (`999` / `!`) لا يدخل مصفوفة الزوايا. يستخدم البرنامج `origPrefix` لتسجيل "كم عدد الدورانات الوسطى قبل العنصر الأصلي N" ويعيّن أرضيات الإجراءات إلى فهارس الزوايا المضغوطة:

الأرضية المعيّنة = الأرضية الأصلية − origPrefix[الأرضية الأصلية]

إذا كانت الأرضية المعيّنة < 1 أو > عدد الزوايا، يُسقط الإجراء. فعّل ماكرو الترجمة `ADOF_DEBUG_MAP` لرؤية تعيين Twirl على stderr.

### 7. الترجمة

التبعيات:
- Windows
- مترجم C++14 (MSVC أو MinGW)
- `nlohmann_json.hpp` v3.12.0 (MIT، رأس واحد)

مثال MSVC:
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

مثال MinGW:
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. كيف تقرأ سجل التصحيح

السجل في ثلاثة أقسام:

- الرأس: bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / عدد keys / عدد planEvents.
- Blocks: سطر لكل مقطع لـ angle/alpha/rev/pl/mid، وسطر لنطاق bpm/beat/segT/T، وسطر لـ holdDur/pauseAdd/actions، وسطر لـ vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT.
- Plan Events: وقت كل حدث INPUT و VK و flags و SHIFT/DOWN/UP و keyIdx.

نصائح الاستكشاف:

- التوقيت خاطئ → راجع segT و pauseAdd و holdDur و bpm;
- مفاتيح ناقصة/زائدة → راجع skip و auto و holdAutoEnd;
- مفاتيح خاطئة → راجع vk و keyIdx;
- حدود البلاطات التلقائية → راجع هل auto= و skip= على الكتل المتوقعة.

### 9. القيود المعروفة

- الالتقاط المخصص للمفاتيح لا يسجل متطلبات Shift؛ المفاتيح الافتراضية تستخدم VkKeyScanA ولا تتأثر.
- استماع المفاتيح يستطلع 256 VK كل 10ms؛ الضغطات السريعة جدًا قد تفوت؛ يمكن التغيير إلى خطاف لوحة مفاتيح منخفض المستوى.
- دقة التوقيت حوالي 1ms، تعتمد على timeBeginPeriod(1) مع مزيج sleep/yield.
- بعد الالتقاط المخصص للمفاتيح، تُضبط g_keymapShift كلها على false.
- سلوك حدود AutoPlayTiles (تخطي مقطع Hold عندما تكون بلاطة نهاية auto = بلاطة بداية Hold) مخصص حسب الطلب، وليس سلوك اللعبة العام؛ راجع السجل أولًا عند تغيير المستوى.
- مقاطع الدوران الأوسط لا تزال تولد ضغطات مفاتيح، والمدة محسوبة من فرق الزاوية؛ إذا كان floor الإجراء في المستوى مكتوبًا بشكل غير طبيعي، فقد يُسقط بعد التعيين.
- إغلاق النافذة أثناء التنفيذ يضبط g_stop ويضم الخيط؛ لن يتجمد.
- مجلد log الفارغ ليس من إنشاء هذا البرنامج؛ هذا البرنامج يستخدم debug\ فقط.

### 10. الأسئلة الشائعة (FAQ)

Q1: لا توجد مستويات في القائمة؟
استخدم Select Folder لاختيار الجذر، أو Select File لإضافة ملف واحد، ثم Refresh.

Q2: لا شيء يحدث بعد Start؟
يجب أن يعرض مربع الحالة Press SPACE to start؛ انتقل إلى اللعبة واضغط SPACE. اضغط ESC للإيقاف.

Q3: المفاتيح مبكرة/متأخرة باستمرار؟
أثناء التنفيذ اضغط ←/→ لإزاحة عامة ±1ms؛ يمكنك أيضًا تغيير Pitch أو offset المستوى.

Q4: Hold لا يعمل؟
تأكد من تحديد Enable Hold وأن أرضية المستوى بها إجراء Hold؛ راجع هل holdDur > 0 في السجل.

Q5: مقاطع البلاطات التلقائية لا تزال تضغط مفاتيح؟
راجع auto= و skip= في السجل؛ AutoPlayTiles تبديل حالة يسري لحظة الوصول إلى الأرضية، وليس تراكم عدّ.

Q6: أين السجل؟
<exe dir>\debug\YYYYMMDD_HHMMSS_debug.txt. Delete Debug يمسحه.

Q7: Custom keymap لا يعمل؟
يُطبق فقط عند الضغط على ESC لإنهاء الاستماع؛ الالتقاط الفارغ يحتفظ بالمفاتيح الأصلية. ملاحظة: الالتقاط المخصص لا يسجل Shift.

Q8: لماذا يوجد مجلد log فارغ؟
ليس من إنشاء هذا البرنامج؛ هذا البرنامج ينشئ debug\ فقط. يمكنك حذفه.

### 11. الترخيص والطرف الثالث

كود هذا المشروع: MIT License، انظر LICENSE في الجذر.

nlohmann_json.hpp من طرف ثالث: JSON for Modern C++ v3.12.0، MIT License، © 2013-2025 Niels Lohmann، https://github.com/nlohmann/json. احتفظ برأس حقوق النشر SPDX في أعلى الملف؛ لا تحذفه.

موارد اللعبة مثل المستويات والصوت والصور مملوكة لمؤلفيها الأصليين؛ هذا المستودع لا يحزمها.

### 12. المساهمة

نرحب بـ Issues / PRs. قبل الإرسال:

- يجب أن يُترجم وفق README;
- لا ترسل debug\ و *.exe و *.obj و .vs\ وغيرها من النواتج;
- اشرح أي ميزة مستوى أو حالة حدية يعالجها التغيير.

---

## Português

### 1. O que é esta ferramenta

ADOFAI Macro é um programa de desktop para Windows (GUI Win32, janela única). Ele:

1. Escaneia a pasta que você especificar e lista todos os níveis `.adofai`;
2. Analisa os dados de ângulo e os eventos de ação do nível;
3. Calcula o tempo exato de cada pressionamento de tecla conforme BPM, mudanças de velocidade, pausas, hold, twirl, multi-planeta, midspin e blocos de reprodução automática;
4. Depois que você pressiona `SPACE`, usa `SendInput` para enviar eventos de teclado ao longo da linha do tempo para a janela em primeiro plano (ou seja, o jogo).

Não é um cheat de memória nem injeta no processo do jogo; apenas simula entrada de teclado. Verifique se o seu uso está de acordo com as regras do jogo e da plataforma.

### 2. Visão geral da interface

A janela tem cerca de 660×720, tamanho fixo. Controles:

- **Lista esquerda**: mostra os caminhos relativos dos `.adofai` escaneados; clique para selecionar. `backup.adofai` fica sempre por último; os demais são ordenados lexicograficamente pelo nome em minúsculas.
- **Select Folder**: escolha a raiz de escaneamento; escaneia subpastas recursivamente.
- **Select File**: adiciona um único arquivo `.adofai` (sem duplicatas; não-`.adofai` é ignorado).
- **Refresh**: reescaneia com a raiz atual.
- **Delete Debug**: limpa todos os arquivos em `debug\` (duas confirmações, mantém subpastas).
- **Start**: analisa o nível selecionado e entra no estado "aguardando SPACE".
- **Pitch**: multiplicador de velocidade, 100 = velocidade original; ≤0 é forçado para 100.
- **Enable Hold**: se converte ações `Hold` em pressionamentos longos.
- **Debug**: se grava um log de depuração antes de começar.
- **HoldTime + s/ms/us**: duração do pressionamento para pressionamentos curtos normais, padrão 100 us.
- **Custom Keymap**: redefina a sequência de teclas.
- **Caixa de status**: mostra `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / mensagens de erro.
- **Caixa de teclas à direita**: mostra a sequência atual de teclas (ex.: `Q 2 3 R O - = \ A X C [SPACE] ' , . L`).

### 3. Início rápido (passo a passo)

1. Coloque `adofai_macro.exe` em qualquer pasta e execute.
2. O programa escaneia automaticamente os `.adofai` no diretório do exe. Se não houver, clique em **Select Folder** para escolher o diretório de níveis do jogo, ou **Select File** para adicionar um arquivo.
3. Clique em um nível na lista esquerda.
4. Ajuste os parâmetros conforme necessário:
   - Acelerar/desacelerar no geral → altere **Pitch**;
   - O nível tem `Hold` e você quer pressionamentos longos automáticos → marque **Enable Hold**;
   - Para depurar → marque **Debug**;
   - Pressionamento curto muito curto/longo → altere **HoldTime** e a unidade.
5. Clique em **Start**; a caixa de status mostra `Press SPACE to start`.
6. Vá para o jogo e pressione `SPACE` no momento certo; o macro começa a executar.
7. Durante a execução:
   - Pressione `ESC` para abortar imediatamente;
   - Pressione `←` para deslocamento global −1ms, `→` para +1ms (disparado uma vez por borda de pressionamento).
8. Ao terminar, a caixa de status mostra `Done, select next`, a seleção da lista é limpa e você pode escolher o próximo nível.

### 4. Detalhes dos parâmetros

#### Pitch (multiplicador de velocidade)
- 100 = velocidade original; 200 = dobro; 50 = metade.
- Implementação: duração de cada segmento `segT /= (pitch / 100)`.
- Afeta apenas a linha do tempo de envio do macro, não a velocidade do jogo. Para corresponder à velocidade do jogo, mantenha ambos consistentes.

#### Enable Hold (modo hold)
- Desligado: todas as teclas são pressionamentos curtos, duração determinada por `HoldTime`.
- Ligado: segmentos de piso com ação `Hold` tornam-se pressionamentos longos ("pressionar → soltar no fim do segmento"); a tecla do segmento anterior é pulada para evitar conflito.
- O momento do pressionamento do hold é o início do segmento `T_before`, e o de soltura é o fim `T` (incluindo batidas extras de Hold e Pause).

#### Debug
- Quando marcado, o log é gravado ao clicar em Start (antes de aguardar SPACE).
- Caminho do log: `<dir do exe>\debug\YYYYMMDD_HHMMSS_debug.txt`; duplicatas recebem `_1`, `_2`.
- Conteúdo: parâmetros de cabeçalho, ângulo/alpha/BPM/beat/segT/intervalo de tempo/string de ações/tecla/skip/auto/holdAutoEnd de cada bloco, e tempo/VK/flags/keyIdx de cada evento de entrada planejado.

#### HoldTime + unidade
- Duração do pressionamento para pressionamentos curtos normais.
- Unidades: `s` (segundos), `ms` (milissegundos), `us` (microssegundos); padrão `us`.
- A duração real do pressionamento também é limitada por "intervalo até a próxima tecla não pulada × 0.8" para garantir soltura antes do próximo pressionamento.

#### Custom Keymap
- Clique no botão para entrar no modo de escuta; a caixa de status mostra `Listening... press keys, ESC to finish`.
- Pressione as teclas desejadas em ordem; a caixa direita mostra os nomes em tempo real.
- Pressione `ESC` para terminar: se a captura não estiver vazia, substitui a sequência atual; se vazia, mostra um aviso e mantém as teclas originais.
- Nota: a captura personalizada não registra requisitos de Shift; teclas de símbolo que precisam de Shift não adicionarão Shift automaticamente.

### 5. Recursos de nível suportados

- **angleData**: matriz numérica de ângulos; `999` significa midspin.
- **pathData**: ângulos mapeados por caracteres; `!` significa midspin.
- **SetSpeed**: quando `speedType` é `Bpm`, use `beatsPerMinute`; quando `Multiplier`/`BpmMultiplier`, use `bpmMultiplier`.
- **Twirl**: inverte a direção de rotação subsequente.
- **MultiPlanet**: `TwoPlanets` / `ThreePlanets`; com três planetas, subtraia 60° do ângulo.
- **Pause**: `duration × beat` adicionado à duração do segmento.
- **Hold**: `beat × 2 × duration` adicionado à duração do segmento; no modo hold todo o segmento é um pressionamento longo.
- **Midspin**: use a diferença de ângulo entre `(prev→next)` e `(prev→mid)` para calcular a rotação extra através de um midspin.
- **AutoPlayTiles**: alternância de estado booleano. Surte efeito no instante em que o piso é alcançado; `true` liga, `false` desliga. Blocos automáticos não pressionam teclas nem consomem índices de tecla. Se o bloco final automático também for um bloco inicial de Hold, o segmento Hold é pulado tanto no modo curto quanto no modo hold.

### 6. Mapeamento de pisos de ação e midspins

O `floor` no nível é o índice original; os midspins (`999` / `!`) não entram na matriz de ângulos. O programa usa `origPrefix` para registrar "quantos midspins precedem o elemento original N" e mapeia pisos de ação para índices de ângulo comprimidos:

Piso mapeado = piso original − origPrefix[piso original]

Se o piso mapeado < 1 ou > o número de ângulos, a ação é descartada. Defina a macro de compilação `ADOF_DEBUG_MAP` para ver o mapeamento de Twirl no stderr.

### 7. Compilação

Dependências:
- Windows
- Compilador C++14 (MSVC ou MinGW)
- `nlohmann_json.hpp` v3.12.0 (MIT, cabeçalho único)

Exemplo MSVC:
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

Exemplo MinGW:
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. Como ler o log de depuração

O log tem três seções:

- Cabeçalho: bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / número de keys / número de planEvents.
- Blocks: uma linha por segmento para angle/alpha/rev/pl/mid, uma linha para o intervalo bpm/beat/segT/T, uma linha para holdDur/pauseAdd/actions, uma linha para vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT.
- Plan Events: tempo, VK, flags, SHIFT/DOWN/UP e keyIdx de cada evento INPUT.

Dicas de depuração:

- Tempo errado → verifique segT, pauseAdd, holdDur, bpm;
- Teclas faltando/sobrando → verifique skip, auto, holdAutoEnd;
- Teclas erradas → verifique vk, keyIdx;
- Limites de blocos automáticos → verifique se auto= e skip= estão nos blocos esperados.

### 9. Limitações conhecidas

- A captura personalizada de teclas não registra requisitos de Shift; teclas padrão usam VkKeyScanA e não são afetadas.
- A escuta de teclas faz polling de 256 VKs a cada 10ms; pressionamentos muito rápidos podem ser perdidos; pode ser alterado para um hook de teclado de baixo nível.
- A precisão temporal é de cerca de 1ms, dependendo de timeBeginPeriod(1) com sleep/yield misto.
- Após a captura personalizada de teclas, g_keymapShift é todo definido como false.
- O comportamento de limite do AutoPlayTiles (pular o segmento Hold quando o bloco final automático = bloco inicial de Hold) é personalizado conforme requisito, não é comportamento genérico do jogo; verifique o log primeiro ao trocar de nível.
- Segmentos de midspin ainda geram pressionamentos, com duração calculada pela diferença de ângulo; se o floor de ação do nível estiver escrito de forma anômala, pode ser descartado após o mapeamento.
- Fechar a janela durante a execução define g_stop e faz join na thread; não trava.
- A pasta log vazia não é gerada por este programa; este programa usa apenas debug\.

### 10. Perguntas frequentes (FAQ)

Q1: Não há níveis na lista?
Use Select Folder para escolher a raiz, ou Select File para adicionar um arquivo, depois Refresh.

Q2: Nada acontece após Start?
A caixa de status deve mostrar Press SPACE to start; vá para o jogo e pressione SPACE. Pressione ESC para abortar.

Q3: As teclas estão sempre adiantadas/atrasadas?
Durante a execução pressione ←/→ para deslocamento global de ±1ms; você também pode alterar Pitch ou o offset do nível.

Q4: Hold não funciona?
Confirme que Enable Hold está marcado e que o piso do nível tem ação Hold; verifique se holdDur > 0 no log.

Q5: Segmentos automáticos ainda pressionam teclas?
Verifique auto= e skip= no log; AutoPlayTiles é uma alternância de estado que surte efeito no instante em que o piso é alcançado, não um acumulador de contagem.

Q6: Onde está o log?
<dir do exe>\debug\YYYYMMDD_HHMMSS_debug.txt. Delete Debug limpa.

Q7: Custom keymap não funciona?
Só é aplicado ao pressionar ESC para terminar a escuta; captura vazia mantém as teclas originais. Nota: a captura personalizada não registra Shift.

Q8: Por que há uma pasta log vazia?
Não é gerada por este programa; este programa só cria debug\. Você pode excluí-la.

### 11. Licença e terceiros

Código deste projeto: MIT License, veja LICENSE na raiz.

nlohmann_json.hpp de terceiros: JSON for Modern C++ v3.12.0, MIT License, © 2013-2025 Niels Lohmann, https://github.com/nlohmann/json. Mantenha o cabeçalho de copyright SPDX no topo do arquivo; não o remova.

Recursos do jogo (níveis, áudio, imagens etc.) pertencem aos autores originais; este repositório não os empacota.

### 12. Contribuindo

Issues / PRs são bem-vindos. Antes de enviar:

- Deve compilar conforme o README;
- Não envie debug\, *.exe, *.obj, .vs\ etc.;
- Explique qual recurso de nível ou caso limite a mudança aborda.

---

## Русский

### 1. Что это за инструмент

ADOFAI Macro — это настольная программа для Windows (Win32 GUI, одно окно). Она:

1. Сканирует указанную вами папку и выводит список всех уровней `.adofai`;
2. Разбирает данные углов и события действий уровня;
3. Вычисляет точное время каждого нажатия клавиши с учётом BPM, изменений скорости, пауз, удержаний, twirl, мультипланет, midspin и автоплей-блоков;
4. После нажатия `SPACE` с помощью `SendInput` отправляет события клавиатуры по временной шкале в текущее активное окно (то есть в игру).

Это не чит через память и не внедрение в процесс игры; программа лишь имитирует ввод с клавиатуры. Убедитесь, что ваш сценарий использования соответствует правилам игры и платформы.

### 2. Обзор интерфейса

Окно около 660×720, фиксированный размер. Элементы:

- **Левый список**: показывает относительные пути найденных `.adofai`; щёлкните для выбора. `backup.adofai` всегда последний; остальные отсортированы лексикографически по имени в нижнем регистре.
- **Select Folder**: выбрать корневую папку сканирования; рекурсивно сканирует подпапки.
- **Select File**: добавить один файл `.adofai` (с удалением дубликатов; не-`.adofai` игнорируются).
- **Refresh**: повторно просканировать с текущей корневой папкой.
- **Delete Debug**: очистить все файлы в `debug\` (два подтверждения, подпапки сохраняются).
- **Start**: разобрать выбранный уровень и перейти в состояние «ожидание SPACE».
- **Pitch**: множитель скорости, 100 = исходная скорость; ≤0 принудительно возвращается к 100.
- **Enable Hold**: преобразовывать ли действия `Hold` в долгие нажатия.
- **Debug**: писать ли отладочный лог перед началом.
- **HoldTime + s/ms/us**: длительность удержания для обычных коротких нажатий, по умолчанию 100 us.
- **Custom Keymap**: переопределить последовательность клавиш.
- **Поле статуса**: показывает `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / сообщения об ошибках.
- **Правое поле клавиш**: показывает текущую последовательность клавиш (например, `Q 2 3 R O - = \ A X C [SPACE] ' , . L`).

### 3. Быстрый старт (пошагово)

1. Поместите `adofai_macro.exe` в любую папку и запустите.
2. Программа автоматически сканирует `.adofai` в каталоге exe. Если их нет, нажмите **Select Folder**, чтобы выбрать каталог уровней игры, или **Select File**, чтобы добавить один файл.
3. Щёлкните уровень в левом списке.
4. При необходимости настройте параметры:
   - Общее ускорение/замедление → измените **Pitch**;
   - В уровне есть `Hold` и нужно автоматическое долгое нажатие → отметьте **Enable Hold**;
   - Для отладки → отметьте **Debug**;
   - Короткое нажатие слишком короткое/длинное → измените **HoldTime** и единицу.
5. Нажмите **Start**; поле статуса покажет `Press SPACE to start`.
6. Переключитесь в игру и нажмите `SPACE` в нужный момент; макрос начнёт выполнение.
7. Во время выполнения:
   - Нажмите `ESC` для немедленного прерывания;
   - Нажмите `←` для глобального смещения −1ms, `→` для +1ms (срабатывает один раз на фронт нажатия).
8. По завершении поле статуса покажет `Done, select next`, выбор в списке сбросится, можно выбрать следующий уровень.

### 4. Подробности параметров

#### Pitch (множитель скорости)
- 100 = исходная скорость; 200 = двойная; 50 = половинная.
- Реализация: длительность каждого сегмента `segT /= (pitch / 100)`.
- Влияет только на временную шкалу отправки макроса, не на скорость самой игры. Чтобы соответствовать скорости игры, держите оба значения согласованными.

#### Enable Hold (режим удержания)
- Выключено: все клавиши — короткие нажатия, длительность определяется `HoldTime`.
- Включено: сегменты пола с действием `Hold` становятся долгими нажатиями («нажать → отпустить в конце сегмента»); клавиша предыдущего сегмента пропускается во избежание конфликта.
- Момент нажатия удержания — начало сегмента `T_before`, момент отпускания — конец сегмента `T` (включая дополнительные доли Hold и Pause).

#### Debug
- При отметке лог записывается при нажатии Start (до ожидания SPACE).
- Путь лога: `<каталог exe>\debug\YYYYMMDD_HHMMSS_debug.txt`; дубликаты получают `_1`, `_2`.
- Содержимое: параметры заголовка, для каждого блока angle/alpha/BPM/beat/segT/интервал времени/строка действий/клавиша/skip/auto/holdAutoEnd, для каждого запланированного события ввода время/VK/flags/keyIdx.

#### HoldTime + единица
- Длительность удержания для обычных коротких нажатий.
- Единицы: `s` (секунды), `ms` (миллисекунды), `us` (микросекунды); по умолчанию `us`.
- Фактическая длительность удержания также ограничивается «интервалом до следующей не пропущенной клавиши × 0.8», чтобы отпускание произошло раньше следующего нажатия.

#### Custom Keymap
- Нажмите кнопку для входа в режим прослушивания; поле статуса покажет `Listening... press keys, ESC to finish`.
- Нажимайте нужные клавиши по порядку; правое поле в реальном времени показывает названия клавиш.
- Нажмите `ESC` для завершения: если захват не пуст, текущая последовательность заменяется; если пуст, показывается подсказка и сохраняются исходные клавиши.
- Примечание: пользовательский захват не записывает требование Shift; символьные клавиши, требующие Shift, не добавят Shift автоматически.

### 5. Поддерживаемые особенности уровней

- **angleData**: числовой массив углов; `999` означает midspin.
- **pathData**: углы, сопоставленные символам; `!` означает midspin.
- **SetSpeed**: если `speedType` — `Bpm`, используется `beatsPerMinute`; если `Multiplier`/`BpmMultiplier` — `bpmMultiplier`.
- **Twirl**: меняет направление последующего вращения.
- **MultiPlanet**: `TwoPlanets` / `ThreePlanets`; для трёх планет вычтите 60° из угла.
- **Pause**: `duration × beat` добавляется к длительности сегмента.
- **Hold**: `beat × 2 × duration` добавляется к длительности сегмента; в режиме удержания весь сегмент — долгое нажатие.
- **Midspin**: используйте разницу углов между `(prev→next)` и `(prev→mid)` для вычисления дополнительного вращения через midspin.
- **AutoPlayTiles**: переключение булевого состояния. Вступает в силу в момент достижения этого пола; `true` включает, `false` выключает. Автоблоки не нажимают клавиши и не занимают индексы клавиш. Если конечный блок авто одновременно является начальным блоком Hold, сегмент Hold пропускается как в коротком, так и в режиме удержания.

### 6. Сопоставление action floor и midspin

`floor` в уровне — исходный индекс; midspin (`999` / `!`) не входят в массив углов. Программа использует `origPrefix`, чтобы записать «сколько midspin предшествует исходному N-му элементу», и сопоставляет action floor со сжатыми индексами углов:

Сопоставленный floor = исходный floor − origPrefix[исходный floor]

Если сопоставленный floor < 1 или > количества углов, действие отбрасывается. Определите макрос компиляции `ADOF_DEBUG_MAP`, чтобы увидеть сопоставление Twirl в stderr.

### 7. Сборка

Зависимости:
- Windows
- Компилятор C++14 (MSVC или MinGW)
- `nlohmann_json.hpp` v3.12.0 (MIT, один заголовок)

Пример MSVC:
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

Пример MinGW:
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. Как читать отладочный лог

Лог состоит из трёх разделов:

- Заголовок: bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / число keys / число planEvents.
- Blocks: одна строка на сегмент для angle/alpha/rev/pl/mid, одна строка для диапазона bpm/beat/segT/T, одна строка для holdDur/pauseAdd/actions, одна строка для vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT.
- Plan Events: время, VK, flags, SHIFT/DOWN/UP и keyIdx каждого события INPUT.

Советы по отладке:

- Неверное время → смотрите segT, pauseAdd, holdDur, bpm;
- Не хватает/лишние клавиши → смотрите skip, auto, holdAutoEnd;
- Неверные клавиши → смотрите vk, keyIdx;
- Границы автоблоков → смотрите, находятся ли auto= и skip= на ожидаемых блоках.

### 9. Известные ограничения

- Пользовательский захват клавиш не записывает требование Shift; клавиши по умолчанию используют VkKeyScanA и не затрагиваются.
- Прослушивание клавиш опрашивает 256 VK каждые 10ms; очень быстрые нажатия могут быть пропущены; можно заменить на низкоуровневый хук клавиатуры.
- Точность по времени около 1ms, зависит от timeBeginPeriod(1) со смешанным sleep/yield.
- После пользовательского захвата клавиш g_keymapShift весь устанавливается в false.
- Пограничное поведение AutoPlayTiles (пропуск сегмента Hold, когда конечный блок авто = начальный блок Hold) настроено по требованию, а не является общим поведением игры; при смене уровня сначала проверьте лог.
- Сегменты midspin всё равно генерируют нажатия, длительность вычисляется по разнице углов; если action floor в уровне записан аномально, после сопоставления он может быть отброшен.
- Закрытие окна во время выполнения устанавливает g_stop и выполняет join потока; зависания не будет.
- Пустая папка log не создаётся этой программой; программа использует только debug\.

### 10. Часто задаваемые вопросы (FAQ)

Q1: В списке нет уровней?
Используйте Select Folder для выбора корня или Select File для добавления файла, затем Refresh.

Q2: После Start ничего не происходит?
Поле статуса должно показывать Press SPACE to start; переключитесь в игру и нажмите SPACE. Нажмите ESC для прерывания.

Q3: Клавиши стабильно раньше/позже?
Во время выполнения нажимайте ←/→ для глобального смещения ±1ms; также можно изменить Pitch или offset уровня.

Q4: Hold не работает?
Убедитесь, что отмечен Enable Hold и у пола уровня есть действие Hold; проверьте, holdDur > 0 в логе.

Q5: Автоблоки всё равно нажимают клавиши?
Смотрите auto= и skip= в логе; AutoPlayTiles — это переключение состояния, вступающее в силу в момент достижения пола, а не накопитель счётчика.

Q6: Где лог?
<каталог exe>\debug\YYYYMMDD_HHMMSS_debug.txt. Delete Debug очищает.

Q7: Custom keymap не работает?
Применяется только при нажатии ESC для завершения прослушивания; пустой захват сохраняет исходные клавиши. Примечание: пользовательский захват не записывает Shift.

Q8: Почему есть пустая папка log?
Она не создаётся этой программой; программа создаёт только debug\. Можно удалить.

### 11. Лицензия и сторонние компоненты

Код этого проекта: MIT License, см. LICENSE в корне.

Сторонний nlohmann_json.hpp: JSON for Modern C++ v3.12.0, MIT License, © 2013-2025 Niels Lohmann, https://github.com/nlohmann/json. Сохраняйте заголовок copyright SPDX вверху файла; не удаляйте его.

Ресурсы игры (уровни, аудио, изображения и т. д.) принадлежат их авторам; этот репозиторий их не включает.

### 12. Участие

Приветствуются Issues / PRs. Перед отправкой:

- Должно компилироваться согласно README;
- Не отправляйте debug\, *.exe, *.obj, .vs\ и т. п.;
- Укажите, какую особенность уровня или пограничный случай затрагивает изменение.

---

## 日本語

### 1. このツールは何か

ADOFAI Macro は Windows デスクトッププログラム（Win32 GUI、単一ウィンドウ）です。以下を行います：

1. 指定したフォルダをスキャンし、すべての `.adofai` 譜面を一覧表示；
2. 譜面内の角度データとアクションイベントを解析；
3. BPM、速度変化、ポーズ、ホールド、トゥワール、マルチプラネット、ミッドスピン、自動プレイタイルの規則に従って、各キー押下の正確な時刻を計算；
4. `SPACE` を押すと、`SendInput` でタイムラインに沿ってキーボードイベントを現在のフォアグラウンドウィンドウ（つまりゲーム）に送信。

メモリ改造のチートではなく、ゲームプロセスに注入もしません。キーボード入力をシミュレートするだけです。使用シーンがゲームおよびプラットフォームの規則に適合しているかご自身で確認してください。

### 2. インターフェース概要

ウィンドウは約 660×720、固定サイズ。コントロール：

- **左リスト**：スキャンされた `.adofai` の相対パスを表示、クリックで選択。`backup.adofai` は常に最後、その他は小文字ファイル名の辞書順。
- **Select Folder**：スキャンルートを選択、サブフォルダを再帰的にスキャン。
- **Select File**：単一の `.adofai` ファイルを追加（重複除去、非 `.adofai` は無視）。
- **Refresh**：現在のルートで再スキャン。
- **Delete Debug**：`debug\` 下の全ファイルをクリア（二回確認、サブフォルダは保持）。
- **Start**：選択した譜面を解析し「SPACE 待ち」状態へ。
- **Pitch**：速度倍率、100 = 原速；≤0 は 100 に強制。
- **Enable Hold**：`Hold` アクションを長押しに変換するか。
- **Debug**：開始前にデバッグログを書くか。
- **HoldTime + s/ms/us**：通常の短押しの押下時間、デフォルト 100 us。
- **Custom Keymap**：キーシーケンスを再定義。
- **ステータスボックス**：`Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / エラーメッセージを表示。
- **右キーボックス**：現在のキーシーケンスを表示（例：`Q 2 3 R O - = \ A X C [SPACE] ' , . L`）。

### 3. クイックスタート（ステップバイステップ）

1. `adofai_macro.exe` を任意のフォルダに置いて実行。
2. プログラムは exe ディレクトリ下の `.adofai` を自動スキャン。ない場合は **Select Folder** でゲームの譜面ディレクトリを選択、または **Select File** で単一ファイルを追加。
3. 左リストでレベルをクリック。
4. 必要に応じてパラメータ調整：
   - 全体を速く/遅く → **Pitch** を変更；
   - 譜面に `Hold` があり自動長押ししたい → **Enable Hold** をチェック；
   - 問題調査 → **Debug** をチェック；
   - 短押しが短すぎる/長すぎる → **HoldTime** と単位を変更。
5. **Start** をクリック、ステータスボックスに `Press SPACE to start` と表示。
6. ゲームに切り替え、適切なタイミングで `SPACE` を押すとマクロが実行開始。
7. 実行中：
   - `ESC` で即時中止；
   - `←` でグローバルオフセット −1ms、`→` で +1ms（押下エッジごとに一回発動）。
8. 終了するとステータスボックスに `Done, select next` と表示、リスト選択がクリアされ、次のレベルを選択可能。

### 4. パラメータ詳細

#### Pitch（速度倍率）
- 100 = 原速；200 = 二倍速；50 = 半速。
- 実装：各セグメントの長さ `segT /= (pitch / 100)`。
- マクロの送信タイムラインのみに影響し、ゲーム自体の速度は変えない。ゲーム内速度と合わせる場合は両者を一致させる。

#### Enable Hold（ホールドモード）
- オフ：すべてのキーは短押し、押下時間は `HoldTime` で決定。
- オン：`Hold` アクションのあるフロアセグメントが長押し（「押下 → セグメント終了で離す」）になる；競合を避けるため前のセグメントのキーはスキップ。
- 長押しの押下時刻はセグメント開始 `T_before`、離す時刻はセグメント終了 `T`（Hold の追加拍と Pause を含む）。

#### Debug
- チェック時、Start をクリックした時点（SPACE 待ちの前）でログを書く。
- ログパス：`<exe ディレクトリ>\debug\YYYYMMDD_HHMMSS_debug.txt`、重複時は `_1`、`_2` を付加。
- 内容：ヘッダパラメータ、各ブロックの angle/alpha/BPM/beat/segT/時間区間/アクション文字列/キー/skip/auto/holdAutoEnd、各計画入力イベントの時刻/VK/flags/keyIdx。

#### HoldTime + 単位
- 通常の短押しの押下時間。
- 単位：`s`（秒）、`ms`（ミリ秒）、`us`（マイクロ秒）、デフォルト `us`。
- 実際の押下時間は「次の非 skip キーまでの間隔 × 0.8」でも制限され、次の押下より前に離すことを保証。

#### Custom Keymap
- ボタンをクリックしてリスニングモードへ、ステータスボックスに `Listening... press keys, ESC to finish` と表示。
- 希望するキーを順に押すと、右ボックスにリアルタイムでキー名が表示。
- `ESC` で終了：キャプチャが空でなければ現在のキーシーケンスを置換；空ならプロンプトを表示し元のキーを保持。
- 注意：カスタムキャプチャは Shift 要件を記録しないため、Shift が必要な記号キーに Shift が自動で付加されない。

### 5. 対応する譜面機能

- **angleData**：数値角度配列、`999` はミッドスピン。
- **pathData**：文字マッピング角度、`!` はミッドスピン。
- **SetSpeed**：`speedType` が `Bpm` のとき `beatsPerMinute`、`Multiplier`/`BpmMultiplier` のとき `bpmMultiplier`。
- **Twirl**：以降の回転方向を反転。
- **MultiPlanet**：`TwoPlanets` / `ThreePlanets`；三惑星のとき角度から 60° を引く。
- **Pause**：`duration × beat` をセグメント長に加算。
- **Hold**：`beat × 2 × duration` をセグメント長に加算；ホールドモードではセグメント全体が長押し。
- **Midspin**：`(prev→next)` と `(prev→mid)` の角度差からミッドスピン跨ぎの追加回転を計算。
- **AutoPlayTiles**：ブール状態トグル。そのフロアに到達した瞬間に有効；`true` でオン、`false` でオフ。自動タイルはキーを押さず、キー番号も消費しない。自動終了タイルが Hold 開始タイルでもある場合、短押し/ホールド両モードでその Hold セグメントをスキップ。

### 6. アクション floor とミッドスピンのマッピング

譜面の `floor` は元の番号；ミッドスピン（`999` / `!`）は角度配列に入らない。プログラムは `origPrefix` で「元の N 番目の要素の前にいくつミッドスピンがあるか」を記録し、アクション floor を圧縮後の角度インデックスにマッピング：

マッピング後 floor = 元 floor − origPrefix[元 floor]

マッピング後 floor < 1 または角度数より大きい場合、アクションは破棄。コンパイルマクロ `ADOF_DEBUG_MAP` を有効にすると stderr で Twirl のマッピングを確認可能。

### 7. ビルド

依存：
- Windows
- C++14 コンパイラ（MSVC または MinGW）
- `nlohmann_json.hpp` v3.12.0（MIT、単一ヘッダ）

MSVC 例：
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

MinGW 例：
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. デバッグログの読み方

ログは三段：

- ヘッダ：bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / keys 数 / planEvents 数。
- Blocks：各セグメントの angle/alpha/rev/pl/mid 行、bpm/beat/segT/T 区間行、holdDur/pauseAdd/actions 行、vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT 行。
- Plan Events：各 INPUT イベントの時刻、VK、flags、SHIFT/DOWN/UP、keyIdx。

調査のヒント：

- 時間が違う → segT、pauseAdd、holdDur、bpm を確認；
- キーが少ない/多い → skip、auto、holdAutoEnd を確認；
- キーが違う → vk、keyIdx を確認；
- 自動タイル境界 → auto= と skip= が期待ブロックにあるか確認。

### 9. 既知の制限

- カスタムキーキャプチャは Shift 要件を記録しない；デフォルトキーは VkKeyScanA を使用し影響なし。
- キーリスニングは 10ms ごとに 256 VK をポーリング；非常に速い連打は取りこぼす可能性；低レベルキーボードフックに変更可能。
- 時間精度は約 1ms、timeBeginPeriod(1) と sleep/yield 混合に依存。
- カスタムキーキャプチャ後、g_keymapShift はすべて false に設定。
- AutoPlayTiles の境界動作（自動終了タイル = Hold 開始タイル時に Hold セグメントをスキップ）は要件に合わせたカスタマイズであり、一般的なゲーム動作ではない；譜面を変える際はまずログを確認。
- ミッドスピンセグメントもキー押下を生成し、長さは角度差で計算；譜面のアクション floor が異常な場合、マッピング後に破棄される可能性。
- 実行中にウィンドウを閉じると g_stop を設定しスレッドを join、ハングしない。
- log 空フォルダは本プログラムが生成したものではない；本プログラムは debug\ のみ使用。

### 10. よくある質問（FAQ）

Q1：リストに譜面がない？
Select Folder でルートを選択、または Select File で単一ファイルを追加し、Refresh。

Q2：Start 後に反応しない？
ステータスボックスが Press SPACE to start を表示するはず；ゲームに切り替えて SPACE を押す。ESC で中止可能。

Q3：キーが全体的に早い/遅い？
実行中に ←/→ で ±1ms のグローバルオフセット；Pitch や譜面の offset も変更可能。

Q4：Hold が効かない？
Enable Hold がチェックされているか、譜面のその floor に Hold アクションがあるか確認；ログで holdDur > 0 か確認。

Q5：自動タイル区間でまだキーが押される？
ログで auto= と skip= を確認；AutoPlayTiles はフロア到達瞬間に有効になる状態トグルであり、カウント累積ではない。

Q6：ログはどこ？
<exe ディレクトリ>\debug\YYYYMMDD_HHMMSS_debug.txt。Delete Debug でクリア。

Q7：カスタムキーマップが効かない？
リスニング終了時に ESC を押したときのみ適用；空キャプチャは元のキーを保持。カスタムは Shift を記録しない点に注意。

Q8：なぜ log 空フォルダがある？
本プログラムが生成したものではない；本プログラムは debug\ のみ作成。削除可能。

### 11. ライセンスと第三者

本プロジェクトのコード：MIT License、ルートの LICENSE を参照。

第三者の nlohmann_json.hpp：JSON for Modern C++ v3.12.0、MIT License、© 2013-2025 Niels Lohmann、https://github.com/nlohmann/json。ファイル先頭の SPDX 著作権ヘッダを保持し、削除しないでください。

譜面、音声、画像などのゲームリソースの著作権は原作者に帰属；本リポジトリはこれらを同梱しません。

### 12. コントリビューション

Issue / PR 歓迎。提出前に：

- README に従ってコンパイルできること；
- debug\、*.exe、*.obj、.vs\ などの成果物を提出しない；
- 変更が対応する譜面機能または境界ケースを説明する。

---

## Deutsch

### 1. Was ist dieses Tool

ADOFAI Macro ist ein Windows-Desktopprogramm (Win32-GUI, einzelnes Fenster). Es:

1. Scannt den von Ihnen angegebenen Ordner und listet alle `.adofai`-Level auf;
2. Analysiert die Winkeldaten und Aktionsereignisse im Level;
3. Berechnet den genauen Zeitpunkt jedes Tastendrucks gemäß BPM, Geschwindigkeitsänderungen, Pausen, Holds, Twirls, Multi-Planet, Midspins und Auto-Play-Kacheln;
4. Nachdem Sie `SPACE` drücken, sendet es mit `SendInput` Tastaturereignisse entlang der Zeitachse an das aktuelle Vordergrundfenster (also das Spiel).

Es ist kein Speicher-Cheat und injiziert nicht in den Spielprozess; es simuliert nur Tastatureingaben. Bitte stellen Sie sicher, dass Ihr Anwendungsfall den Spiel- und Plattformregeln entspricht.

### 2. Oberflächenübersicht

Das Fenster ist etwa 660×720, feste Größe. Steuerelemente:

- **Linke Liste**: zeigt gescannte `.adofai`-Relativpfade; Klick zum Auswählen. `backup.adofai` steht immer zuletzt; der Rest ist lexikografisch nach Kleinbuchstaben-Dateinamen sortiert.
- **Select Folder**: Scan-Stammordner wählen; scannt Unterordner rekursiv.
- **Select File**: eine einzelne `.adofai`-Datei hinzufügen (dedupliziert; Nicht-`.adofai` wird ignoriert).
- **Refresh**: mit aktuellem Stammordner neu scannen.
- **Delete Debug**: alle Dateien unter `debug\` löschen (zwei Bestätigungen, Unterordner bleiben).
- **Start**: ausgewähltes Level analysieren und in den Zustand „Warten auf SPACE“ wechseln.
- **Pitch**: Geschwindigkeitsmultiplikator, 100 = Originalgeschwindigkeit; ≤0 wird auf 100 zurückgesetzt.
- **Enable Hold**: ob `Hold`-Aktionen in lange Drücke umgewandelt werden.
- **Debug**: ob vor dem Start ein Debug-Log geschrieben wird.
- **HoldTime + s/ms/us**: Haltezeit für normale kurze Drücke, Standard 100 us.
- **Custom Keymap**: Tastenfolge neu definieren.
- **Statusfeld**: zeigt `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / Fehlermeldungen.
- **Rechtes Tastenfeld**: zeigt die aktuelle Tastenfolge (z. B. `Q 2 3 R O - = \ A X C [SPACE] ' , . L`).

### 3. Schnellstart (Schritt für Schritt)

1. Legen Sie `adofai_macro.exe` in einen beliebigen Ordner und starten Sie es.
2. Das Programm scannt automatisch `.adofai` im exe-Verzeichnis. Falls keine vorhanden, klicken Sie **Select Folder**, um das Level-Verzeichnis des Spiels zu wählen, oder **Select File**, um eine einzelne Datei hinzuzufügen.
3. Klicken Sie ein Level in der linken Liste an.
4. Passen Sie die Parameter nach Bedarf an:
   - Insgesamt schneller/langsamer → **Pitch** ändern;
   - Level hat `Hold` und Sie wollen automatische lange Drücke → **Enable Hold** aktivieren;
   - Zur Fehlersuche → **Debug** aktivieren;
   - Kurzer Druck zu kurz/lang → **HoldTime** und Einheit ändern.
5. Klicken Sie **Start**; das Statusfeld zeigt `Press SPACE to start`.
6. Wechseln Sie ins Spiel und drücken Sie `SPACE` zum richtigen Zeitpunkt; das Makro beginnt.
7. Während der Ausführung:
   - `ESC` zum sofortigen Abbruch;
   - `←` für globalen Offset −1ms, `→` für +1ms (einmal pro Druckflanke ausgelöst).
8. Nach Ende zeigt das Statusfeld `Done, select next`, die Listenauswahl wird gelöscht, Sie können das nächste Level wählen.

### 4. Parameterdetails

#### Pitch (Geschwindigkeitsmultiplikator)
- 100 = Originalgeschwindigkeit; 200 = doppelt; 50 = halb.
- Implementierung: Segmentdauer `segT /= (pitch / 100)`.
- Beeinflusst nur die Sendezeitachse des Makros, nicht die Spielgeschwindigkeit. Um mit der Spielgeschwindigkeit übereinzustimmen, halten Sie beide konsistent.

#### Enable Hold (Hold-Modus)
- Aus: alle Tasten sind kurze Drücke, Dauer durch `HoldTime` bestimmt.
- Ein: Boden-Segmente mit `Hold`-Aktion werden zu langen Drücken („drücken → am Segmentende loslassen“); die Taste des vorherigen Segments wird übersprungen, um Konflikte zu vermeiden.
- Der Druckzeitpunkt des Holds ist der Segmentstart `T_before`, der Loslasszeitpunkt das Segmentende `T` (einschließlich Hold-Zusatzbeats und Pause).

#### Debug
- Bei Aktivierung wird das Log beim Klick auf Start (vor dem Warten auf SPACE) geschrieben.
- Log-Pfad: `<exe-Verzeichnis>\debug\YYYYMMDD_HHMMSS_debug.txt`; Duplikate erhalten `_1`, `_2`.
- Inhalt: Header-Parameter, pro Block angle/alpha/BPM/beat/segT/Zeitbereich/Aktionsstring/Taste/skip/auto/holdAutoEnd, pro geplantem Eingabeereignis Zeit/VK/flags/keyIdx.

#### HoldTime + Einheit
- Haltezeit für normale kurze Drücke.
- Einheiten: `s` (Sekunden), `ms` (Millisekunden), `us` (Mikrosekunden); Standard `us`.
- Die tatsächliche Haltezeit wird zusätzlich durch „Abstand zur nächsten nicht übersprungenen Taste × 0.8“ begrenzt, damit das Loslassen vor dem nächsten Druck erfolgt.

#### Custom Keymap
- Klicken Sie die Schaltfläche, um in den Listening-Modus zu wechseln; das Statusfeld zeigt `Listening... press keys, ESC to finish`.
- Drücken Sie die gewünschten Tasten der Reihe nach; das rechte Feld zeigt die Tastennamen in Echtzeit.
- `ESC` beendet: Ist die Aufnahme nicht leer, wird die aktuelle Tastenfolge ersetzt; ist sie leer, erscheint ein Hinweis und die Originaltasten bleiben.
- Hinweis: Die benutzerdefinierte Aufnahme zeichnet keine Shift-Anforderungen auf; Symboltasten, die Shift benötigen, fügen Shift nicht automatisch hinzu.

### 5. Unterstützte Level-Funktionen

- **angleData**: numerisches Winkelarray; `999` bedeutet Midspin.
- **pathData**: zeichengemappte Winkel; `!` bedeutet Midspin.
- **SetSpeed**: wenn `speedType` `Bpm` ist, `beatsPerMinute` verwenden; bei `Multiplier`/`BpmMultiplier` `bpmMultiplier`.
- **Twirl**: kehrt die folgende Rotationsrichtung um.
- **MultiPlanet**: `TwoPlanets` / `ThreePlanets`; bei drei Planeten 60° vom Winkel abziehen.
- **Pause**: `duration × beat` wird zur Segmentdauer addiert.
- **Hold**: `beat × 2 × duration` wird zur Segmentdauer addiert; im Hold-Modus ist das ganze Segment ein langer Druck.
- **Midspin**: Winkeldifferenz zwischen `(prev→next)` und `(prev→mid)` zur Berechnung der zusätzlichen Rotation über einen Midspin verwenden.
- **AutoPlayTiles**: boolescher Zustandswechsel. Wirkt in dem Moment, in dem dieser Boden erreicht wird; `true` ein, `false` aus. Auto-Kacheln drücken keine Tasten und verbrauchen keine Tastenindizes. Wenn die Auto-Endkachel auch Hold-Startkachel ist, wird das Hold-Segment sowohl im Kurzdruck- als auch im Hold-Modus übersprungen.

### 6. Zuordnung von Action-Floors und Midspins

Der `floor` im Level ist der Originalindex; Midspins (`999` / `!`) gelangen nicht ins Winkelarray. Das Programm verwendet `origPrefix`, um zu erfassen, „wie viele Midspins dem originalen N-ten Element vorangehen“, und ordnet Action-Floors komprimierten Winkelindizes zu:

Zugeordneter Floor = Original-Floor − origPrefix[Original-Floor]

Ist der zugeordnete Floor < 1 oder > Anzahl der Winkel, wird die Aktion verworfen. Definieren Sie das Kompilierungsmakro `ADOF_DEBUG_MAP`, um die Twirl-Zuordnung auf stderr zu sehen.

### 7. Build

Abhängigkeiten:
- Windows
- C++14-Compiler (MSVC oder MinGW)
- `nlohmann_json.hpp` v3.12.0 (MIT, einzelner Header)

MSVC-Beispiel:
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

MinGW-Beispiel:
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. Debug-Log lesen

Das Log hat drei Abschnitte:

- Header: bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / Anzahl keys / Anzahl planEvents.
- Blocks: eine Zeile pro Segment für angle/alpha/rev/pl/mid, eine Zeile für bpm/beat/segT/T-Bereich, eine Zeile für holdDur/pauseAdd/actions, eine Zeile für vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT.
- Plan Events: Zeit, VK, flags, SHIFT/DOWN/UP und keyIdx jedes INPUT-Ereignisses.

Fehlersuche-Tipps:

- Falsche Zeit → segT, pauseAdd, holdDur, bpm prüfen;
- Fehlende/überzählige Tasten → skip, auto, holdAutoEnd prüfen;
- Falsche Tasten → vk, keyIdx prüfen;
- Auto-Kachel-Grenzen → prüfen, ob auto= und skip= auf den erwarteten Blöcken liegen.

### 9. Bekannte Einschränkungen

- Die benutzerdefinierte Tastenaufnahme zeichnet keine Shift-Anforderungen auf; Standardtasten verwenden VkKeyScanA und sind nicht betroffen.
- Das Tasten-Listening pollt alle 10ms 256 VKs; sehr schnelle wiederholte Drücke können verpasst werden; kann auf einen Low-Level-Tastatur-Hook umgestellt werden.
- Zeitgenauigkeit etwa 1ms, abhängig von timeBeginPeriod(1) mit gemischtem sleep/yield.
- Nach benutzerdefinierter Tastenaufnahme wird g_keymapShift komplett auf false gesetzt.
- Das Grenzverhalten von AutoPlayTiles (Hold-Segment überspringen, wenn Auto-Endkachel = Hold-Startkachel) ist anforderungsgemäß angepasst, kein allgemeines Spielverhalten; prüfen Sie beim Levelwechsel zuerst das Log.
- Midspin-Segmente erzeugen weiterhin Tastendrücke, Dauer aus Winkeldifferenz berechnet; wenn der Action-Floor des Levels abnormal geschrieben ist, kann er nach der Zuordnung verworfen werden.
- Schließen des Fensters während der Ausführung setzt g_stop und joint den Thread; kein Hängen.
- Der leere log-Ordner wird nicht von diesem Programm erzeugt; dieses Programm verwendet nur debug\.

### 10. Häufige Fragen (FAQ)

Q1: Keine Level in der Liste?
Mit Select Folder den Stamm wählen oder Select File eine Datei hinzufügen, dann Refresh.

Q2: Nach Start passiert nichts?
Das Statusfeld sollte Press SPACE to start zeigen; ins Spiel wechseln und SPACE drücken. ESC bricht ab.

Q3: Tasten durchgehend zu früh/zu spät?
Während der Ausführung ←/→ für ±1ms globalen Offset; auch Pitch oder Level-Offset ändern.

Q4: Hold funktioniert nicht?
Prüfen, ob Enable Hold aktiviert ist und der Floor des Levels eine Hold-Aktion hat; im Log prüfen, ob holdDur > 0.

Q5: Auto-Kachel-Segmente drücken noch Tasten?
Im Log auto= und skip= prüfen; AutoPlayTiles ist ein Zustandswechsel, der in dem Moment wirkt, in dem der Floor erreicht wird, kein Zählerakkumulator.

Q6: Wo ist das Log?
<exe-Verzeichnis>\debug\YYYYMMDD_HHMMSS_debug.txt. Delete Debug leert es.

Q7: Custom Keymap funktioniert nicht?
Wird erst beim Drücken von ESC zum Beenden des Listenings angewendet; leere Aufnahme behält die Originaltasten. Hinweis: Benutzerdefinierte Aufnahme zeichnet Shift nicht auf.

Q8: Warum gibt es einen leeren log-Ordner?
Wird nicht von diesem Programm erzeugt; dieses Programm erstellt nur debug\. Kann gelöscht werden.

### 11. Lizenz und Drittanbieter

Code dieses Projekts: MIT License, siehe LICENSE im Stammverzeichnis.

Drittanbieter nlohmann_json.hpp: JSON for Modern C++ v3.12.0, MIT License, © 2013-2025 Niels Lohmann, https://github.com/nlohmann/json. Den SPDX-Copyright-Header oben in der Datei beibehalten; nicht entfernen.

Spielressourcen wie Level, Audio, Bilder sind urheberrechtlich geschützt durch ihre Autoren; dieses Repository bündelt sie nicht.

### 12. Mitwirken

Issues / PRs willkommen. Vor dem Einreichen:

- Muss gemäß README kompilieren;
- Keine debug\-, *.exe-, *.obj-, .vs\-Artefakte einreichen;
- Erklären, welche Level-Funktion oder welcher Grenzfall durch die Änderung behandelt wird.

---

## Français

### 1. Qu'est-ce que cet outil

ADOFAI Macro est un programme de bureau Windows (GUI Win32, fenêtre unique). Il :

1. Analyse le dossier que vous spécifiez et liste tous les niveaux `.adofai` ;
2. Analyse les données d'angle et les événements d'action du niveau ;
3. Calcule le moment exact de chaque appui de touche selon BPM, changements de vitesse, pauses, holds, twirls, multi-planète, midspins et tuiles auto-play ;
4. Après que vous appuyez sur `SPACE`, utilise `SendInput` pour envoyer les événements clavier le long de la chronologie à la fenêtre au premier plan (c'est-à-dire le jeu).

Ce n'est pas un cheat mémoire et il n'injecte pas dans le processus du jeu ; il simule uniquement la saisie clavier. Veuillez vérifier que votre utilisation respecte les règles du jeu et de la plateforme.

### 2. Aperçu de l'interface

La fenêtre fait environ 660×720, taille fixe. Contrôles :

- **Liste de gauche** : affiche les chemins relatifs des `.adofai` analysés ; cliquez pour sélectionner. `backup.adofai` est toujours en dernier ; le reste est trié lexicographiquement par nom de fichier en minuscules.
- **Select Folder** : choisir la racine d'analyse ; analyse récursivement les sous-dossiers.
- **Select File** : ajouter un seul fichier `.adofai` (dédoublonné ; non-`.adofai` ignoré).
- **Refresh** : réanalyser avec la racine actuelle.
- **Delete Debug** : vider tous les fichiers sous `debug\` (deux confirmations, conserve les sous-dossiers).
- **Start** : analyser le niveau sélectionné et passer en état « attente de SPACE ».
- **Pitch** : multiplicateur de vitesse, 100 = vitesse d'origine ; ≤0 est forcé à 100.
- **Enable Hold** : convertir ou non les actions `Hold` en appuis longs.
- **Debug** : écrire ou non un journal de débogage avant de commencer.
- **HoldTime + s/ms/us** : durée d'appui pour les appuis courts normaux, par défaut 100 us.
- **Custom Keymap** : redéfinir la séquence de touches.
- **Champ d'état** : affiche `Select a level` / `Parsing...` / `Press SPACE to start` / `Done, select next` / messages d'erreur.
- **Champ de touches à droite** : affiche la séquence actuelle (ex. `Q 2 3 R O - = \ A X C [SPACE] ' , . L`).

### 3. Démarrage rapide (étape par étape)

1. Placez `adofai_macro.exe` dans n'importe quel dossier et lancez-le.
2. Le programme analyse automatiquement les `.adofai` du répertoire de l'exe. S'il n'y en a pas, cliquez **Select Folder** pour choisir le répertoire des niveaux du jeu, ou **Select File** pour ajouter un seul fichier.
3. Cliquez sur un niveau dans la liste de gauche.
4. Ajustez les paramètres selon vos besoins :
   - Accélérer/ralentir globalement → modifier **Pitch** ;
   - Le niveau a `Hold` et vous voulez des appuis longs automatiques → cocher **Enable Hold** ;
   - Pour déboguer → cocher **Debug** ;
   - Appui court trop court/long → modifier **HoldTime** et l'unité.
5. Cliquez **Start** ; le champ d'état affiche `Press SPACE to start`.
6. Passez au jeu et appuyez sur `SPACE` au bon moment ; le macro commence.
7. Pendant l'exécution :
   - Appuyez sur `ESC` pour interrompre immédiatement ;
   - Appuyez sur `←` pour un décalage global −1ms, `→` pour +1ms (déclenché une fois par front d'appui).
8. À la fin, le champ d'état affiche `Done, select next`, la sélection de la liste est effacée, vous pouvez choisir le niveau suivant.

### 4. Détails des paramètres

#### Pitch (multiplicateur de vitesse)
- 100 = vitesse d'origine ; 200 = double vitesse ; 50 = demi-vitesse.
- Implémentation : durée de chaque segment `segT /= (pitch / 100)`.
- Affecte uniquement la chronologie d'envoi du macro, pas la vitesse du jeu. Pour correspondre à la vitesse du jeu, gardez les deux cohérents.

#### Enable Hold (mode hold)
- Désactivé : toutes les touches sont des appuis courts, durée déterminée par `HoldTime`.
- Activé : les segments de sol avec action `Hold` deviennent des appuis longs (« appuyer → relâcher à la fin du segment ») ; la touche du segment précédent est ignorée pour éviter les conflits.
- Le moment d'appui du hold est le début du segment `T_before`, le moment de relâchement est la fin du segment `T` (y compris les battements supplémentaires de Hold et Pause).

#### Debug
- Coché, le journal est écrit au clic sur Start (avant l'attente de SPACE).
- Chemin du journal : `<répertoire exe>\debug\YYYYMMDD_HHMMSS_debug.txt` ; les doublons reçoivent `_1`, `_2`.
- Contenu : paramètres d'en-tête, pour chaque bloc angle/alpha/BPM/beat/segT/intervalle de temps/chaîne d'actions/touche/skip/auto/holdAutoEnd, pour chaque événement d'entrée planifié temps/VK/flags/keyIdx.

#### HoldTime + unité
- Durée d'appui pour les appuis courts normaux.
- Unités : `s` (secondes), `ms` (millisecondes), `us` (microsecondes) ; par défaut `us`.
- La durée d'appui réelle est aussi plafonnée par « intervalle jusqu'à la prochaine touche non ignorée × 0.8 » pour garantir le relâchement avant l'appui suivant.

#### Custom Keymap
- Cliquez le bouton pour entrer en mode écoute ; le champ d'état affiche `Listening... press keys, ESC to finish`.
- Appuyez les touches souhaitées dans l'ordre ; le champ de droite affiche les noms en temps réel.
- Appuyez sur `ESC` pour terminer : si la capture est non vide, remplace la séquence actuelle ; si vide, affiche un message et conserve les touches d'origine.
- Note : la capture personnalisée n'enregistre pas les besoins de Shift ; les touches de symbole nécessitant Shift n'ajouteront pas Shift automatiquement.

### 5. Fonctionnalités de niveau prises en charge

- **angleData** : tableau numérique d'angles ; `999` signifie midspin.
- **pathData** : angles mappés par caractères ; `!` signifie midspin.
- **SetSpeed** : quand `speedType` est `Bpm`, utiliser `beatsPerMinute` ; quand `Multiplier`/`BpmMultiplier`, utiliser `bpmMultiplier`.
- **Twirl** : inverse la direction de rotation suivante.
- **MultiPlanet** : `TwoPlanets` / `ThreePlanets` ; avec trois planètes, soustraire 60° de l'angle.
- **Pause** : `duration × beat` ajouté à la durée du segment.
- **Hold** : `beat × 2 × duration` ajouté à la durée du segment ; en mode hold, tout le segment est un appui long.
- **Midspin** : utiliser la différence d'angle entre `(prev→next)` et `(prev→mid)` pour calculer la rotation supplémentaire à travers un midspin.
- **AutoPlayTiles** : bascule d'état booléen. Prend effet à l'instant où ce sol est atteint ; `true` active, `false` désactive. Les tuiles auto n'appuient pas de touches et ne consomment pas d'indices de touche. Si la tuile de fin auto est aussi une tuile de début Hold, le segment Hold est ignoré en mode appui court comme en mode hold.

### 6. Mappage des floors d'action et des midspins

Le `floor` du niveau est l'indice d'origine ; les midspins (`999` / `!`) n'entrent pas dans le tableau d'angles. Le programme utilise `origPrefix` pour enregistrer « combien de midspins précèdent l'élément original N » et mappe les floors d'action vers des indices d'angle compressés :

Floor mappé = floor original − origPrefix[floor original]

Si le floor mappé < 1 ou > nombre d'angles, l'action est abandonnée. Définissez la macro de compilation `ADOF_DEBUG_MAP` pour voir le mappage Twirl sur stderr.

### 7. Compilation

Dépendances :
- Windows
- Compilateur C++14 (MSVC ou MinGW)
- `nlohmann_json.hpp` v3.12.0 (MIT, en-tête unique)

Exemple MSVC :
cl /std:c++14 /EHsc /O2 adofai_macro.cpp /link winmm.lib user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib

Exemple MinGW :
g++ -std=c++14 -O2 adofai_macro.cpp -o adofai_macro.exe -lwinmm -lcomctl32 -lshell32 -lole32

### 8. Comment lire le journal de débogage

Le journal comporte trois sections :

- En-tête : bpm0 / N / planetsInit / pitch / holdSec / enableHold / totalTime / nombre de keys / nombre de planEvents.
- Blocks : une ligne par segment pour angle/alpha/rev/pl/mid, une ligne pour la plage bpm/beat/segT/T, une ligne pour holdDur/pauseAdd/actions, une ligne pour vk/needShift/isHold/skip/auto/holdAutoEnd/downT/upT.
- Plan Events : temps, VK, flags, SHIFT/DOWN/UP et keyIdx de chaque événement INPUT.

Conseils de débogage :

- Mauvais timing → vérifier segT, pauseAdd, holdDur, bpm ;
- Touches manquantes/en trop → vérifier skip, auto, holdAutoEnd ;
- Mauvaises touches → vérifier vk, keyIdx ;
- Limites des tuiles auto → vérifier si auto= et skip= sont sur les blocs attendus.

### 9. Limitations connues

- La capture personnalisée de touches n'enregistre pas les besoins de Shift ; les touches par défaut utilisent VkKeyScanA et ne sont pas affectées.
- L'écoute des touches interroge 256 VK toutes les 10ms ; des appuis très rapides peuvent être manqués ; peut être changé en hook clavier bas niveau.
- La précision temporelle est d'environ 1ms, dépendant de timeBeginPeriod(1) avec sleep/yield mixte.
- Après capture personnalisée, g_keymapShift est entièrement mis à false.
- Le comportement limite d'AutoPlayTiles (ignorer le segment Hold quand la tuile de fin auto = tuile de début Hold) est personnalisé selon demande, pas un comportement générique du jeu ; vérifiez d'abord le journal lors du changement de niveau.
- Les segments midspin génèrent toujours des appuis, durée calculée par différence d'angle ; si le floor d'action du niveau est écrit anormalement, il peut être abandonné après mappage.
- Fermer la fenêtre pendant l'exécution met g_stop et joint le thread ; ne bloque pas.
- Le dossier log vide n'est pas généré par ce programme ; ce programme n'utilise que debug\.

### 10. FAQ

Q1 : Pas de niveaux dans la liste ?
Utilisez Select Folder pour choisir la racine, ou Select File pour ajouter un fichier, puis Refresh.

Q2 : Rien après Start ?
Le champ d'état doit afficher Press SPACE to start ; passez au jeu et appuyez sur SPACE. ESC interrompt.

Q3 : Touches systématiquement en avance/retard ?
Pendant l'exécution appuyez ←/→ pour un décalage global ±1ms ; vous pouvez aussi modifier Pitch ou l'offset du niveau.

Q4 : Hold ne fonctionne pas ?
Vérifiez qu'Enable Hold est coché et que le floor du niveau a une action Hold ; vérifiez holdDur > 0 dans le journal.

Q5 : Les segments auto appuient encore des touches ?
Vérifiez auto= et skip= dans le journal ; AutoPlayTiles est une bascule d'état qui prend effet à l'instant où le floor est atteint, pas un accumulateur de comptage.

Q6 : Où est le journal ?
<répertoire exe>\debug\YYYYMMDD_HHMMSS_debug.txt. Delete Debug le vide.

Q7 : Custom keymap ne fonctionne pas ?
Ne s'applique qu'en appuyant sur ESC pour terminer l'écoute ; une capture vide conserve les touches d'origine. Note : la capture personnalisée n'enregistre pas Shift.

Q8 : Pourquoi un dossier log vide ?
N'est pas généré par ce programme ; ce programme crée seulement debug\. Vous pouvez le supprimer.

### 11. Licence et tiers

Code de ce projet : MIT License, voir LICENSE à la racine.

nlohmann_json.hpp tiers : JSON for Modern C++ v3.12.0, MIT License, © 2013-2025 Niels Lohmann, https://github.com/nlohmann/json. Conservez l'en-tête de copyright SPDX en haut du fichier ; ne le supprimez pas.

Les ressources du jeu (niveaux, audio, images, etc.) appartiennent à leurs auteurs d'origine ; ce dépôt ne les inclut pas.

### 12. Contribuer

Issues / PRs bienvenues. Avant de soumettre :

- Doit compiler selon le README ;
- Ne pas soumettre debug\, *.exe, *.obj, .vs\, etc. ;
- Expliquer quelle fonctionnalité de niveau ou cas limite le changement traite.
