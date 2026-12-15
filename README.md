# libseat · 图书馆座位预约系统

> 程序设计综合课程设计 · 第三学期 · C++11
> 配套指导书：`output/20261214-libseat-guide/stage3/图书馆座位预约系统_课程设计实施指导书.docx`

这是一个「起步骨架」：基础数据、时段、预约、取消、CSV 持久化、业务时钟已经跑通；
签到 / 签退 / 超时 / 违约 / 报表留成了 TODO，规则写在注释里，由你自己填。

---

## 一、5 分钟跑起来

### 方式 A：Dev-C++ 6.3（推荐）

1. 打开 Dev-C++ → 文件 → 打开 → 选 `src/main.cpp`
2. 按 **F11**（编译并运行）

> 如果报 `g++: internal compiler error` 或找不到头文件，检查：
> 工具 → 编译选项 → 编译器 → 勾选「编译时加入以下命令」→ 填 `-std=c++11`

### 方式 B：命令行

```bash
build.bat
```

脚本会自动找 Dev-C++ 自带的 g++，找不到就手动改 `build.bat` 里的路径。

### 第一次运行

选 `8 → 2`（生成示例数据），会建好：

- 区域 `Z01` 三楼自习区
- 座位 `A01`–`A05`
- 学生 `S001` 张甲 / `S002` 李乙 / `S003` 王丙
- 时段 `S0001` 2026-10-05 09:00–10:00

然后选 `8 → 1` 把业务时间设成 `2026-10-05 08:30:00`，再去 `2` 新建预约，就能看到数据落进 `data/reservations.csv`。

---

## 二、目录结构

```text
libseat/
├── src/
│   ├── main.cpp                    入口 + 菜单
│   ├── util/
│   │   ├── Result.h                统一返回结果（成功 / 失败码 / 中文原因）
│   │   └── TimeUtil.h              时间戳、格式化、区间重叠
│   ├── domain/
│   │   └── Models.h                七个业务对象 + 状态枚举
│   ├── repository/
│   │   └── Store.h                 CSV 读写、内存索引、原子写
│   └── service/
│       ├── DisciplineService.h     违约与资格      ← 1 个 TODO
│       ├── BookingService.h        时段与预约（已完成，当样板看）
│       ├── AttendanceService.h     签到签退超时    ← 3 个 TODO
│       └── ReportService.h         使用报表        ← 2 个 TODO
├── data/                           运行时数据（CSV + clock.txt）
├── build.bat
└── README.md
```

> 为什么全是 `.h`？因为这样 Dev-C++ 只要编译 `main.cpp` 一个文件就能跑，不用建工程。
> 每个 `.h` 是一个模块，职责是分开的 —— 这就是「模块化设计」。

---

## 三、当前完成度

| 功能 | 对应规则 | 状态 | 在哪 |
|------|---------|------|------|
| 区域 / 座位 / 学生 / 时段 建模 | R01 | ✅ 完成 | `domain/Models.h` |
| 建时段（同日不重叠校验） | R01 | ✅ 完成 | `BookingService::createSlot` |
| 预约（六重校验） | R02 | ✅ 完成 | `BookingService::book` |
| 取消（仅开始前） | R02 | ✅ 完成 | `BookingService::cancel` |
| CSV 持久化 + 原子写 | F06 | ✅ 完成 | `repository/Store.h` |
| 业务时钟（可人工设置） | D02 | ✅ 完成 | `main.cpp` |
| **签到** | R03 | ⬜ TODO | `AttendanceService::checkIn` |
| **签退** | R03 | ⬜ TODO | `AttendanceService::checkOut` |
| **超时检查** | R03 | ⬜ TODO | `AttendanceService::sweepNoShow` |
| **违约与暂停** | R04 | ⬜ TODO | `DisciplineService::recordViolation` |
| **使用报表** | R05 | ⬜ TODO | `ReportService::buildSlotReport` |

> 在编辑器里搜 `TODO(你来实现)`，会直接跳到 6 个待写函数。

---

## 四、TODO 清单（按建议顺序）

| 顺序 | 函数 | 指导书章节 | 验收标准 |
|------|------|-----------|---------|
| 1 | `checkIn` | 5.5 | 09:15:00 签到成功，09:15:01 被拒 |
| 2 | `checkOut` | 5.6 | 09:40 签退后使用时长 30 分钟 |
| 3 | `sweepNoShow` | 5.7 | 同一批数据连点两次，只处理 1 次 |
| 4 | `recordViolation` | 5.8 | 同月第 3 次违约生成暂停，第 4 次不重复 |
| 5 | `buildSlotReport` + `rateText` | 5.9 | 5 座 × 60 分钟、用了 30 分钟 → `10.00%` |

---

## 五、Git 工作流约定

```bash
git status              # 看改了哪些文件
git diff                # 看具体改了哪几行
git add -A              # 暂存全部改动
git commit -m "feat(attendance): 实现签到，处理 15 分钟边界"
git push                # 推到 GitHub
```

### commit message 约定

| 前缀 | 什么时候用 | 例子 |
|------|-----------|------|
| `feat` | 加新功能 | `feat(attendance): 实现签到` |
| `fix` | 修 bug | `fix(booking): 取消后索引没刷新` |
| `docs` | 改文档 | `docs: 补运行说明` |
| `refactor` | 不改行为，只调结构 | `refactor(store): 抽取 saveAtomic` |
| `test` | 加测试 | `test: 补 E02 边界用例` |
| `chore` | 杂事 | `chore: 更新 .gitignore` |

### 版本标签

```bash
git tag -a v1.0 -m "V1.0 基础版本：F01-F05 全部完成"
git push --tags
```

V1.0 打完标签再动 V2.0 的代码 —— 这样随时能 `git checkout v1.0` 回去看基础版本长什么样。

---

## 六、常见问题

**1. 双击 exe 一闪而过 / 找不到 data 目录**

程序会自动找数据目录：先看当前目录的 `data/`（认里面的 `.gitkeep`），再看上一级的 `../data/`。
所以不管在仓库根目录跑，还是在 `src/` 里跑，都会落到仓库根目录的 `data/` 上。
如果两处都找不到，程序会在当前目录新建一个 `data/` —— 这时候检查一下是不是把 exe 拷到别的地方去了。

**2. 中文乱码**

`main.cpp` 开头有 `system("chcp 65001 > nul");`，要求源文件是 **UTF-8** 编码。
Dev-C++ 里如果显示乱码：编辑 → 编码 → 选 UTF-8，另存一次。

**3. 编译报 `stoi` / `to_string` 相关错误**

那是 C++11 的函数。确认编译选项里有 `-std=c++11`。

**4. 改了代码但运行结果没变**

Dev-C++ 有时不会自动重编。按 F9（仅编译）再按 F10（运行），或者关掉 exe 窗口重新 F11。

**5. `data/` 里出现 `.tmp` / `.bak` 文件**

正常，是原子写留下的备份。`*.tmp` `*.bak` 已经在 `.gitignore` 里，不会提交。

---

## 七、下一步

- [ ] 把 6 个 TODO 填完 → 跑通 E01–E04 → `git tag v1.0`
- [ ] 按指导书第 9 章做 CR-18 候补变更 → `git tag v2.0`
- [ ] 写 20 条测试用例，把结果贴进报告
