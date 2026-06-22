# 紫光展锐 AI Coding 企业培训 —— 课堂演示手册

> **培训**：紫光展锐 AI Coding 企业落地培训（5 课 × 2 小时）
> **代码库**：srsRAN_4G（开源 4G/5G 软件无线电协议栈，C/C++）
> **演示代码根目录**：`/root/course/code/ziguangzhanrui_2/srsRAN_4G/`
> **版本**：v1（2026-06-08）

---

## 目录

- [第一课：AI Coding 企业落地全景](#第一课ai-coding-企业落地全景)
- [第二课：Claude Code 深度解析](#第二课claude-code-深度解析)
- [第三课：构建 AI 原生代码库](#第三课构建-ai-原生代码库)（✅ 完整演示步骤）
- [第四课：AI 原生开发工作流](#第四课ai-原生开发工作流)
- [第五课：全自动化与组织治理](#第五课全自动化与组织治理)

---

## 全局课前准备

每次上课前确认：

```bash
# 1. Claude Code 可用
claude --version

# 2. 代码库可构建
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
cmake --build build -j$(nproc) 2>&1 | tail -5

# 3. 测试可运行
cd build && ctest -R common --output-on-failure | tail -5

# 4. Python 环境
python3 -c "from mcp.server.fastmcp import FastMCP; print('FastMCP OK')"

# 5. 格式化工具
clang-format --version
```

---

## 第一课：AI Coding 企业落地全景

> **主题**：AI Coding 行业趋势、标杆案例、三层体系（工具/流程/组织）、成熟度模型
> **演示时长**：约 15min（以 PPT 讲解为主）
> **PPTX**：`AI Coding企业落地培训-第一课.pptx`

### 演示概览

| 编号 | 演示名称 | 时长 | 说明 |
|------|---------|------|------|
| 1-1 | Claude Code 基础操作演示 | 5min | 打开项目、提问、代码导航 |
| 1-2 | Cursor/Copilot/Claude Code 对比 | 5min | 三工具同一任务对比 |
| 1-3 | 成熟度自评表填写 | 5min | 引导学员定位当前水平 |

> 📝 第一课以理论认知为主，演示步骤待补充。

---

## 第二课：Claude Code 深度解析

> **主题**：ReAct 范式、Harness 五层架构、记忆系统、Sub-Agent、Skills/Hooks/Rules、Headless + MCP
> **演示时长**：约 45min（5 个实机演示）
> **PPTX**：`AI Coding企业落地培训-第二课_终版.pptx`
> **代码库**：srsRAN_4G（开源 4G/5G 软件无线电协议栈，C/C++）
> **前置条件**：已安装 Claude Code、GCC/G++、CMake 3.5+、Python 3

### 演示概览

| 编号 | 演示名称 | 时长 | 说明 |
|------|---------|------|------|
| 2-1 | Agent Loop | 10min | 一条指令，25 轮循环 |
| 2-2 | Langfuse 可观测性 | 5min | 亲眼看到 Agent 的思考过程 |
| 2-3 | CLAUDE.md 四层体系 | 10min | Context 管理的核心 |
| 2-4 | Stop Hook 语法守护 | 10min | C 代码语法检查门禁 |
| 2-5 | Multi-Agent 并行审查 | 10min | 三个独立视角审查同一份代码 |

### 环境准备（所有演示共用）

```bash
# 1. 进入项目目录（替换为你的实际路径）
cd ~/srsRAN_4G

# 2. 安装构建依赖（Ubuntu/Debian，首次需要）
sudo apt install -y build-essential cmake libfftw3-dev libmbedtls-dev \
    libboost-program-options-dev libconfig++-dev libsctp-dev

# 3. 构建项目（首次约 5-10 分钟，后续增量编译很快）
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ..
make -j$(nproc)
cd ..

# 4. 确认工具可用
gcc --version    # 需要 GCC
g++ --version    # 需要 G++
cmake --version  # 需要 CMake 3.5+
python3 --version  # 需要 Python 3
```

> 如果编译过程中报其他依赖缺失，参见 [srsRAN_4G 官方构建文档](https://docs.srsran.com/projects/4g/en/latest/general/source/1_installation.html)。

---

### 演示 2-1：Agent Loop —— 一条指令，25 轮循环

> **对应课程**：第一小节「发出一条消息后，到底发生了什么」
>
> **你将看到**：Claude Code 如何在"思考→行动→观察"循环中，自主完成跨文件代码修改。

#### 背景知识

srsRAN_4G 的错误码定义在 `lib/include/srsran/config.h`：

```c
#define SRSRAN_SUCCESS                  0
#define SRSRAN_ERROR                   -1
#define SRSRAN_ERROR_INVALID_INPUTS    -2
#define SRSRAN_ERROR_TIMEOUT           -3
#define SRSRAN_ERROR_INVALID_COMMAND   -4
#define SRSRAN_ERROR_OUT_OF_BOUNDS     -5
#define SRSRAN_ERROR_CANT_START        -6
#define SRSRAN_ERROR_ALREADY_STARTED   -7
#define SRSRAN_ERROR_RX_EOF            -8
```

8 个扁平的宏定义，值从 0 到 -8。`radio_recv_fnc`（`srsue/src/phy/sync.cc:972`）在射频接收失败时返回通用的 `SRSRAN_ERROR`（-1），无法区分具体原因。

#### 执行步骤

**Step 1：确认干净状态**

```bash
git status    # 应无未提交修改
grep 'SRSRAN_ERROR_RADIO_RECV_FAIL' lib/include/srsran/config.h
# 应无输出（-9 尚不存在）
```

**Step 2：在 Claude Code 中发送指令**

在项目根目录打开终端，启动 Claude Code：
```bash
cd ~/srsRAN_4G   # 确保在项目根目录
claude            # 启动 Claude Code 交互模式
```

然后发送以下指令：

```
srsRAN_4G 的 sync::radio_recv_fnc 在射频接收失败时返回通用的 SRSRAN_ERROR，
请新增一个专用错误码 SRSRAN_ERROR_RADIO_RECV_FAIL 并让相关调用点正确处理它。
```

**Step 3：观察 Agent Loop 过程**

Claude Code 会自动执行多轮循环（实测约 25 轮），核心路径如下：

| 阶段 | Claude 在做什么 | 使用的工具 | 观察结果 |
|------|---------------|----------|---------|
| 阅读理解 | 搜索错误码定义 | Grep | 找到 `config.h`，8 个宏，-1 到 -8 |
| 阅读理解 | 定位 `radio_recv_fnc` | Grep | 找到 `sync.cc:972`，返回通用 `SRSRAN_ERROR` |
| 阅读理解 | 查看调用方 | Read | `run_idle_state:670` 用 `== SRSRAN_SUCCESS` 判断 |
| 阅读理解 | 搜索全局引用 | Grep | `search.cc` 回调 + `ue_sync.c` 的 `< 0` 检查 |
| 动手修改 | 新增错误码 | Edit | `config.h` 加 `#define SRSRAN_ERROR_RADIO_RECV_FAIL -9` |
| 动手修改 | 替换返回值 + 更新分支 | Edit | `sync.cc` 两处修改 |
| 自我验证 | 构建检查 | Bash | `cmake --build` 编译通过 |

**重点观察**：前 4-5 轮全在"阅读理解"，只有最后 2-3 轮才"动手改"——和优秀工程师的工作方式一样。

**Step 4：验证结果**

```bash
# 查看修改了哪些文件
git diff --stat
# 预期：2 files changed, 7 insertions(+), 2 deletions(-)

# 查看具体变更
git diff

# 构建验证
cd build && make -j$(nproc) && cd ..
# 预期：100% 编译通过
```

#### 预期代码变更

**config.h**（新增 1 行）：
```c
#define SRSRAN_ERROR_RX_EOF            -8
#define SRSRAN_ERROR_RADIO_RECV_FAIL   -9   // ← 新增
```

**sync.cc**（修改 2 处）：

修改 1 —— `radio_recv_fnc` 返回专用错误码（并补一行日志）：
```cpp
// 第 981 行附近
if (not radio_h->rx_now(data, rf_timestamp)) {
    phy_logger.error("SYNC:  radio reception failed");
    return SRSRAN_ERROR_RADIO_RECV_FAIL;  // 原来是 SRSRAN_ERROR
}
```

修改 2 —— `run_idle_state` 增加专门处理分支：
```cpp
// 第 670 行附近
int recv_ret = radio_recv_fnc(dummy_buffer, &rx_time);
if (recv_ret == SRSRAN_ERROR_RADIO_RECV_FAIL) {
    Error("SYNC:  Radio reception failed while in IDLE_RX");
} else if (recv_ret > SRSRAN_SUCCESS) {
    srsran::console("SYNC:  Receiving from radio while in IDLE_RX\n");
}
```

#### 设计思路

1. **为什么新增 -9 而不改现有值？** 递减分配保持连续性，不影响已有代码。
2. **为什么只改了 2 个文件？** Claude 分析了 `ue_sync.c` 的调用链，发现 C 层用 `< 0` 判断——`-9 < 0` 天然成立，不需要改。**不改，反而是正确的决策。**
3. **为什么最后要跑构建？** Agent 的自我校验——改完代码必须验证能编译通过。

#### 恢复（完成后）

```bash
git restore lib/include/srsran/config.h srsue/src/phy/sync.cc
```

---

### 演示 2-2：Langfuse 可观测性 —— 亲眼看到 Agent 的思考过程

> **对应课程**：第一小节「Langfuse 实证」
>
> **你将看到**：Agent Loop 每一轮的完整执行轨迹——Prompt、工具调用、返回值。

#### 背景知识

Langfuse 是开源的 LLM 可观测性平台。配置后，Claude Code 的每条指令都会在 Langfuse 中留下完整的 Trace。

#### 前置配置

Langfuse 的连接信息已配置在 `.claude/settings.local.json`：

```json
{
  "env": {
    "LANGFUSE_PUBLIC_KEY": "pk-lf-cc-workspace-bot-local",
    "LANGFUSE_SECRET_KEY": "sk-lf-cc-workspace-bot-local",
    "LANGFUSE_BASE_URL": "http://localhost:3000",
    "CC_LF_APP_ID": "srsran-4g-dev",
    "CC_LF_FRAMEWORK_SESSION_ID": "srsran-4g-interactive",
    "CC_LF_CHANNEL_KEY": "claude-code-cli",
    "CC_LF_USER_OPEN_ID": "BennieWoodcec@greenmail.net"
  }
}
```

前 3 个是 Langfuse 的连接凭证；后 4 个 `CC_LF_*` 是上报维度标签——`APP_ID` 区分应用、`FRAMEWORK_SESSION_ID` 串起同一会话的多条 Trace、`CHANNEL_KEY` 标记来源渠道、`USER_OPEN_ID` 关联用户。配好后在 Langfuse 里可以按这些维度筛选。

如果你有自己的 Langfuse 实例，替换上面的 Key 和 URL 即可。没有 Langfuse 的话可以跳过本演示（不影响其他演示）。

#### 执行步骤

**Step 1**：确保 Langfuse 服务运行中

```bash
curl -s http://localhost:3000/api/public/health
# 预期：{"status":"OK","version":"3.x.x"}
```

**Step 2**：执行演示一的指令（或任意 Claude Code 指令）

**Step 3**：打开 Langfuse 界面 `http://localhost:3000`

**Step 4**：在 Trace 列表中找到最近的执行记录，点击进入

#### 看什么

| 区域 | 要观察的内容 | 教学意义 |
|------|------------|---------|
| Trace 列表 | 执行时间、总耗时、Token 消耗 | 每条指令都可追溯 |
| Span 树 | 多轮嵌套结构 | Agent Loop 循环的可视化 |
| Generation 详情 | prompt 完整内容 | CLAUDE.md 如何被注入上下文 |
| Tool Call 详情 | 工具名 + 输入参数 + 返回结果 | Claude 搜了什么、读了哪些行 |
| Token 统计 | 缓存读/写比例 | 多轮循环的缓存命中率（通常 95%+） |

#### 关键认知

CLAUDE.md 的内容被拼装在 prompt 的**稳定段**中——内容不变就能命中 prompt cache，每一轮循环都低成本复用。这就是为什么缓存命中率能到 95% 以上。

---

### 演示 2-3：CLAUDE.md 四层体系 —— Context 管理的核心

> **对应课程**：第二小节「CLAUDE.md 的四层加载优先级」
>
> **你将看到**：企业级、用户级、项目级、本地级四层 CLAUDE.md 各放什么、怎么协作。

#### 背景知识

CLAUDE.md 的每一行，都会在每次 Session 中注入上下文。它有四层，从低到高叠加：

```
优先级（从低到高）：
┌────────────────────────────────────┐
│ ④ 本地级：CLAUDE.local.md         │ ← 最高，不入 git
├────────────────────────────────────┤
│ ③ 项目级：CLAUDE.md               │ ← 提交 git，团队共享
├────────────────────────────────────┤
│ ② 用户级：~/.claude/CLAUDE.md      │ ← 跨项目生效
├────────────────────────────────────┤
│ ① 企业级：/etc/claude-code/CLAUDE.md │ ← IT 下发，不可违反
└────────────────────────────────────┘
```

#### 查看四层示例

本项目已包含项目级和本地级，另有企业级和用户级的示例文件：

**第三层：项目级** `./CLAUDE.md`（约 50 行，提交 git，团队共享）

```bash
cat CLAUDE.md
```

包含：模块结构表、编码约定、代码质量工具（Coverity/MISRA/clang-format）、构建命令、Skill 路由表。Skill 路由指向的文件标注了"待创建"——这些将在第三课中实际创建。

核心设计原则：
- **Less is More**——每一行都有"房租"，占上下文空间
- **具体优于泛泛**——不写"遵循最佳实践"，写"新增错误码递减分配"
- **渐进式披露**——核心信息在 CLAUDE.md，详细步骤指向 Skill 文件

**第四层：本地级** `./CLAUDE.local.md`（不提交 git，个人便签）

```bash
cat CLAUDE.local.md
```

包含：当前 JIRA 任务号、分支名、交叉编译目标、本地环境信息。**每天开工前花 30 秒更新，任务结束就清空。**

**第一层：企业级**（安全铁律）

```bash
cat examples/CLAUDE_企业级示例.md
```

```markdown
### 安全红线（违反即阻断 CR）
- 禁止使用 gets()/sprintf()/strcpy() → 用 fgets/snprintf/strncpy
- 禁止裸 new/malloc → 使用 RAII 或团队封装的内存池
- 密钥、IMSI/Ki 不得出现在代码或注释中

### 合规要求
- MISRA C:2012 强制规则必须遵守
- Coverity 扫描 Critical/High 告警必须在合入前清零
```

由 IT 统一下发。即使项目层怎么写，也不能违反这些安全红线。

**第二层：用户级**（个人偏好）

```bash
cat examples/CLAUDE_用户级示例.md
```

```markdown
- 所有对话使用中文，commit message 用英文
- 改动超过 3 个文件时，先列出修改计划让我确认
- 遇到不确定的 3GPP 条款，标注 "VERIFY:" 让我人工确认
```

跨项目生效。你的个人舒适区。

#### 关键认知

- 四层关系：企业级 = 铁律，用户级 = 偏好，项目级 = 共识，本地级 = 便签
- 后面的覆盖前面的，但**不能违反企业级的安全红线**
- 项目级 CLAUDE.md 40 多行就够——关键是每一行都是 AI **必须知道**的信息

---

### 演示 2-4：Stop Hook —— C 代码语法检查门禁

> **对应课程**：第五小节「Hooks——安装好的被动技能」
>
> **你将看到**：Claude Code 改完代码后，Stop Hook 自动触发语法检查；有错误时 Claude 自动修复。

#### 背景知识

Hook 是**被动技能**——装好就永远触发，100% 确定性执行，不需要模型判断。

Stop Hook 在 Claude 说"任务完成"时触发，独有 `continue:true` 能力——可以强制 Claude 继续修复。

Hook 脚本的约定：
- `exit 0` = 检查通过，正常结束
- `exit 2` = 有意阻止，Claude 读取 stdout 中的 JSON 并尝试修复
- `stdout` = 给 Claude 读的 JSON
- `stderr` = 给人看的调试信息（**不要混淆！**）

#### 文件说明

**Hook 脚本**：`hooks/stop_check_syntax.py`

```bash
cat hooks/stop_check_syntax.py
```

核心逻辑：
1. `git diff --name-only` 找到本次修改的 C/C++ 文件（`.c/.cc/.cpp/.h/.hpp`）
2. C 文件用 `gcc -fsyntax-only -std=c11`，C++ 文件用 `g++ -fsyntax-only -std=c++14`
3. 有语法错误 → `exit 2` + stdout JSON 告诉 Claude 去修
4. 全部通过 → `exit 0`（仅在 stderr 打印一行汇总，stdout 不输出 JSON）

关键设计点：
- **防死循环**：检查 `stop_hook_active` 字段，如果已经重试过就放行
- **stderr/stdout 分离**：调试日志走 stderr，阻断 JSON 才走 stdout——如果混淆了，Claude 会把调试文本当指令解析
- **include 路径对齐真实构建**：srsRAN 的 `#include` 以仓库根为基准（如 `srsue/hdr/phy/sync.h`），脚本把仓库根、`lib/include`、`srsue/hdr`、`srsenb/hdr` 都加进 `-I`；若 `build/` 存在还会补上生成头文件目录（`build/lib/include`），尽量贴近 `compile_commands.json` 的真实编译环境
- **语言适配**：脚本用 Python 写只是方便演示，你完全可以用 C、Shell 或任何语言

**Hook 配置**：`.claude/settings.local.json`（与演示二的 `env` 同处一个文件）

```json
{
  "hooks": {
    "Stop": [{
      "matcher": "",
      "hooks": [{
        "type": "command",
        "command": "python3 \"$CLAUDE_PROJECT_DIR/hooks/stop_check_syntax.py\""
      }]
    }]
  }
}
```

> `$CLAUDE_PROJECT_DIR` 是 Claude Code 注入的环境变量，指向项目根目录。用它拼绝对路径，无论从哪个工作目录触发 Hook 都能正确定位脚本——比相对路径 `hooks/stop_check_syntax.py` 更稳健。

#### 手动测试 Hook

不需要启动 Claude Code，可以直接测试三种场景：

**场景 1：无 C/C++ 文件修改 → 通过**

```bash
echo '{}' | python3 hooks/stop_check_syntax.py
# stdout:（无）
# stderr: No C/C++ files modified, skipping syntax check.
# exit code: 0
```

**场景 2：有正确修改 → 通过**

```bash
# 先制造一个正确的修改
echo '#define SRSRAN_ERROR_RADIO_RECV_FAIL -9' >> lib/include/srsran/config.h
echo '{}' | python3 hooks/stop_check_syntax.py
# stdout:（无，放行时不输出 JSON）
# stderr: Syntax check passed for 1 file(s).
# exit code: 0

# 恢复
git restore lib/include/srsran/config.h
```

**场景 3：有语法错误 → 阻止**

```bash
# 故意引入语法错误
echo 'int broken syntax here' >> lib/include/srsran/config.h
echo '{}' | python3 hooks/stop_check_syntax.py
# stdout: {"decision": "block", "reason": "Syntax errors in 1 file(s)...", "continue": true}
# stderr: Syntax check found 1 error(s) in N file(s): ...
# exit code: 2

# 恢复
git restore lib/include/srsran/config.h
```

> 放行（exit 0）时脚本只往 stderr 写一行汇总、**stdout 不输出任何 JSON**；只有阻断（exit 2）时才往 stdout 写 `{"decision":"block","reason":...,"continue":true}`。Claude 读 stdout 的 JSON 来决定是否继续修复。

#### 在 Claude Code 中体验

让 Claude 修改 C/C++ 代码，完成后 Stop Hook 会自动触发。如果引入了语法错误，你会看到 Claude **自动修复并重新检查**——整个过程无需人工干预。

#### 进阶方向

实际嵌入式项目中，`gcc -fsyntax-only` 可能因缺少外部库头文件而误报。更工业级的做法：

```bash
# 使用 compile_commands.json + clang-tidy
clang-tidy --quiet -p build/ <file>
```

CMake 已配置 `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`，`build/compile_commands.json` 包含了完整的编译参数。

---

### 演示 2-5：Multi-Agent —— 三个独立视角审查同一份代码

> **对应课程**：第六小节「Multi-Agent——一个人变一支团队」
>
> **你将看到**：3 个 AI Agent 从安全、质量、架构三个角度并行审查同一份代码变更。

#### 背景知识

Multi-Agent 的第一价值不是并行，是**上下文隔离**。

> 让写代码的人 Review 自己的代码，就像让厨师品尝自己做了一百次的菜——品不出问题。

每个 SubAgent 启动时上下文是干净的，不带先入为主，只把结论带回来。

#### 自定义 Agent 定义

三个只读审查 Agent 已创建在 `.claude/agents/` 下：

**安全审查 Agent** `.claude/agents/security-reviewer.md`：

```bash
cat .claude/agents/security-reviewer.md
```

```yaml
---
name: security-reviewer
description: 审查代码变更的安全性。
tools: Read, Grep, Glob          # 注意：没有 Edit/Write/Bash
model: sonnet                     # 指定用 Sonnet 模型
---
```

审查维度：缓冲区溢出（CWE-120）、MISRA 合规、错误码值域冲突、密钥泄漏。

**代码质量 Agent** `.claude/agents/code-quality-reviewer.md`：

审查维度：命名规范、编号连续性、单元测试覆盖、日志完整性。

**架构兼容性 Agent** `.claude/agents/architecture-reviewer.md`：

审查维度：调用链兼容性（`< 0` 检查）、ABI 兼容、跨模块一致性。

关键设计点：
- **tools 只有 Read/Grep/Glob**——物理上只能看、不能改。比"希望你别改"更可靠。
- **model: sonnet**——审查任务用 Sonnet 就够了，不需要 Opus。省成本。

#### 执行步骤

**Step 1：应用演示一的代码变更**

```bash
# 方式一：先跑完演示一，保留修改不恢复（推荐）

# 方式二：手动修改（如果已恢复干净状态）
# 在 lib/include/srsran/config.h 的 #define SRSRAN_ERROR_RX_EOF -8 后面加一行：
#   #define SRSRAN_ERROR_RADIO_RECV_FAIL -9
# 在 srsue/src/phy/sync.cc:981 将 return SRSRAN_ERROR 改为 return SRSRAN_ERROR_RADIO_RECV_FAIL
# 在 srsue/src/phy/sync.cc:670 修改 if 分支（详见演示一的"预期代码变更"）
```

确认修改已应用：
```bash
git diff --stat
# 预期：config.h (+1), sync.cc (+6, -2)
```

**Step 2：在 Claude Code 中启动多 Agent Review**

```
基于当前的 git diff，请并行启动 3 个子 Agent 进行 review：

1. 安全审查 Agent（/security-reviewer）：值域冲突？未处理的错误路径？
2. 代码质量 Agent（/code-quality-reviewer）：命名规范？编号连续？测试覆盖？
3. 架构兼容性 Agent（/architecture-reviewer）：ue_sync.c 的 < 0 检查兼容吗？

请汇总三份报告，标注每个发现的优先级。
```

**Step 3：观察结果**

三个 Agent 会各自独立审查代码。实测中，**所有 3 个 Agent 独立发现了同一个核心问题**：

> C 层 `ue_sync.c:722` 的 `receive_samples()` 函数将所有负返回值统一映射为 `SRSRAN_ERROR`(-1)。新增的 `-9` 在 `< 0` 检查中会被正确拦截（不会崩溃），但错误码的区分信息在这里被吞没了。

这意味着新错误码的区分能力仅在 `run_idle_state` 直接调用路径中生效，在 CAMPING 状态（通过 `srsran_ue_sync_zerocopy` 间接调用）下会被抹成通用 `-1`。

**这个发现是真实的、非平凡的**——人类 Code Review 容易漏掉这种跨 C/C++ 边界的错误码吞没。

#### 预期 Review 报告

| Agent | 核心发现 | 级别 |
|-------|---------|------|
| 安全审查 | `ue_sync.c:722` 将 -9 覆写为 -1，CAMPING 路径无法感知新错误码 | Critical |
| 安全审查 | `run_idle_state` 中 -8 到 -1 的负值被静默忽略 | High |
| 代码质量 | 命名和编号均正确（-9 连续递减） | Pass |
| 代码质量 | 缺少对新错误码的单元测试 | Low |
| 架构兼容 | `< 0` 检查天然兼容 -9，无崩溃风险 | Pass |
| 架构兼容 | NR 路径 `sync_sa` 未同步更新 | Low |

#### 恢复

```bash
git restore lib/include/srsran/config.h srsue/src/phy/sync.cc
```

---

### 项目文件总览

```
srsRAN_4G/
├── 课堂演示README.md               ← 本文件
│
├── CLAUDE.md                       ← 演示三：项目级 CLAUDE.md
├── CLAUDE.local.md                 ← 演示三：本地级（不入 git）
│
├── .claude/
│   ├── settings.local.json         ← Langfuse 配置 + Hook 配置
│   └── agents/
│       ├── security-reviewer.md    ← 演示五：安全审查 Agent
│       ├── code-quality-reviewer.md
│       └── architecture-reviewer.md
│
├── hooks/
│   └── stop_check_syntax.py        ← 演示四：Stop Hook 脚本
│
├── examples/
│   ├── CLAUDE_企业级示例.md         ← 演示三：企业级 CLAUDE.md 示例
│   └── CLAUDE_用户级示例.md         ← 演示三：用户级 CLAUDE.md 示例
│
├── build/                          ← 构建产出
│
├── lib/include/srsran/config.h     ← 错误码定义（演示一核心文件）
├── srsue/src/phy/sync.cc           ← PHY 同步模块（演示一核心文件）
└── [srsRAN_4G 其他代码...]
```

---

### 速查：课程核心概念与演示映射

| 课程概念 | 一句话 | 哪个演示体现 |
|---------|--------|------------|
| Agent Loop | 思考→行动→观察的循环，一条指令自动跑 25 轮 | 演示一 |
| ReAct 范式 | Reasoning + Acting，所有 Agentic AI 的标准范式 | 演示一 |
| LLM 可观测性 | 每一轮循环的 Prompt 和工具调用都可追溯 | 演示二 |
| Prompt Cache | CLAUDE.md 在稳定段中，缓存命中率 95%+ | 演示二 |
| CLAUDE.md 四层 | 企业级=铁律，用户级=偏好，项目级=共识，本地级=便签 | 演示三 |
| Less is More | CLAUDE.md 每一行都有"房租"，项目级 40 行就够 | 演示三 |
| 渐进式披露 | 核心放 CLAUDE.md，详细步骤指向 Skill 文件 | 演示三 |
| Hook = 被动技能 | 装好就永远触发，100% 确定性，不靠模型自觉 | 演示四 |
| exit 2 + continue:true | Stop Hook 独有能力，强制 Claude 继续修复 | 演示四 |
| 上下文隔离 | 每个 SubAgent 上下文干净，不带先入为主 | 演示五 |
| 物理只读 | tools 不含 Edit/Write/Bash，物理上做不到修改 | 演示五 |
| 多模型分层 | 审查用 Sonnet，架构决策用 Opus，搜索用 Haiku | 演示五 |


---

## 第三课：构建 AI 原生代码库

> **主题**：AI 原生代码库四大支柱——知识建设、Skill × MCP、迭代闭环、安全防护
> **演示时长**：约 44min（8 个演示）
> **正文**：`正文/第三课_完整正文_v5.md`
> **演示设计**：`/root/course/code/ziguangzhanrui_2/srsRAN_4G/演示设计/`

### 演示总览

| 编号 | 演示名称 | 时长 | 模块 | 对应正文 |
|------|---------|------|------|---------|
| 三-1 | CLAUDE.md 初始化 | 4min | 知识建设 | §1.2 |
| 三-2A | HTML 全景可视化 | 4min | 知识建设 | §1.3（给人看） |
| 三-2B | CODEMAP 生成 + LLM Wiki 回扣 | 4min | 知识建设 | §1.3（给 Agent 看）+ §1.0 回扣 |
| 三-3 | AST 索引与 clangd LSP | 4min | 知识建设 | §1.4 |
| 三-4 | Coverity MCP Server 搭建 | 5min | Skill × MCP | §2.4.2 |
| 三-5 | Coverity Skill 开发+测试 | 9min | Skill × MCP | §2.4.3-2.4.4 |
| 三-6 | dev-iterate Skill + 迭代闭环 | 9min | 迭代闭环 | §3.2-3.4 |
| 三-7 | 多 Agent 并行安全审查 | 5min | 安全防护 | §4.1.3 |

### 课前准备清单（CRITICAL）

```bash
# ===== P0 必做 =====

# 演示三-1: 备份 CLAUDE.md
ls /root/course/code/ziguangzhanrui_2/srsRAN_4G/CLAUDE.md

# 演示三-3: clangd + LSP 插件
clangd --version
ls /root/course/code/ziguangzhanrui_2/srsRAN_4G/build/compile_commands.json
# 课前在 Claude Code 中执行:
# /plugin install clangd-lsp@claude-plugins-official
# /plugin list  → 确认 clangd-lsp: enabled
# 启动一次让索引完成

# 演示三-4: FastMCP + mock 数据
python3 -c "from mcp.server.fastmcp import FastMCP; print('OK')"
python3 -c "import json; d=json.load(open('/root/course/code/ziguangzhanrui_2/srsRAN_4G/coverity-mcp-server/mock_findings.json')); print(f'{len(d)} findings loaded')"

# 演示三-6: dev-iterate Skill + clang-format + Stop Hook
ls /root/course/code/ziguangzhanrui_2/srsRAN_4G/.claude/skills/dev-iterate/SKILL.md
clang-format --version
ls /root/course/code/ziguangzhanrui_2/srsRAN_4G/hooks/stop_check_syntax.py

# 演示三-7: Agent 定义文件
ls /root/course/code/ziguangzhanrui_2/srsRAN_4G/.claude/agents/*.md

# ===== P1 推荐 =====

# 演示三-7: cppcheck 对比数据
which cppcheck || echo "建议安装: apt install cppcheck"

# 演示三-3: 提前跑无 LSP 对比数据
```

### 演示逻辑递进

```
第一节：知识建设（16min 演示 + 8min PPT）
  [PPT] §1.0 LLM Wiki 方法论（Karpathy 推文引入，三实体/三操作/两文件/chip-wiki/RAG 决策）
  [PPT] §1.1 四层知识全景图（LLM Wiki → 四层结构过渡）
  演示三-1 → CLAUDE.md（§1.2 Layer 1）—— AI 认识项目基础信息
  演示三-2A → HTML 全景视图（§1.3 Layer 2 给人看）—— 团队成员理解项目
  演示三-2B → CODEMAP 生成（§1.3 Layer 2 给 Agent 看）—— AI 理解代码结构（回扣 §1.0 三操作）
  演示三-3 → AST 索引 + LSP（§1.4 Layer 3）—— AI 拥有编译器级搜索
  [PPT] §1.5 增量维护 —— 知识保持新鲜

第二节：Skill × MCP（14min 演示 + 20min PPT + 2min 休息）
  [PPT] Skill/MCP 判断标准 + 场景全景 + 四阶段理论
  演示三-4 → MCP 搭建 + ToolSearch —— 给 AI "手"
  演示三-5 → Skill 开发+测试 —— 给 AI "脑"

第三节：迭代闭环（9min 演示 + 8min PPT）
  [PPT] 效益对比 + 完整流程
  演示三-6 → dev-iterate Skill + 三层守护 —— AI 自主编译测试修复

第四节：安全防护（5min 演示 + 14min PPT）
  [PPT] CVE 冲击 + 安全知识库 + 架构
  演示三-7 → 多 Agent 安全审查 —— AI 受控安全运行
  [PPT] PreToolUse Hook 过程安全
```

### 各演示间串联要点

| 衔接点 | 前→后 | 讲师串场词 |
|--------|-------|----------|
| Layer 1→2（人） | 三-1→三-2A | "CLAUDE.md 是给 AI 的入口——但团队成员也需要全景理解" |
| Layer 2（人→Agent） | 三-2A→三-2B | "HTML 给人看全局——CODEMAP 给 Agent 看精确位置。还记得刚才讲的 LLM Wiki 三操作？CODEMAP 就是 Ingest 的产物" |
| Layer 2→3 | 三-2B→三-3 | "CODEMAP 是知识层——AST 是编译器层，两者互补" |
| 知识→工具 | 三-3→三-4 | "知识建设让 AI 理解代码——MCP 让 AI 连接外部系统" |
| 工具→流程 | 三-4→三-5 | "MCP 管数据拉取——Skill 管分流流程" |
| Skill→闭环 | 三-5→三-6 | "分流出 TRUE POSITIVE——然后 AI 进入修复闭环" |
| 闭环→安全 | 三-6→三-7 | "AI 能自主修复——但修复的安全性谁来保证？" |

---

### 演示三-1：CLAUDE.md 初始化（4min）

> **模块**：知识建设 · §1.2 Layer 1 基础信息
> **目标**：从零生成 CLAUDE.md，演示渐进式披露和 Review 流程

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G

# 备份现有 CLAUDE.md，模拟从零开始
cp CLAUDE.md CLAUDE.md.bak
mv CLAUDE.md CLAUDE.md.bak_demo
mkdir -p docs
```

#### 关键文件

| 文件 | 用途 |
|------|------|
| `CLAUDE.md` | 生成产物（Layer 1 基础信息） |
| `README.md` / `CMakeLists.txt` | 输入源 |
| `docs/build-guide.md` | 渐进式披露目标（详细构建说明） |
| `docs/naming-conventions.md` | 渐进式披露目标（命名规范） |
| 参考产物 | `企业培训/001-紫光展锐/第三课_实测/CLAUDE_md_demo.md`（161 行） |

#### 演示步骤

**Step 1：生成 CLAUDE.md（~1.5min）**

在 Claude Code 中粘贴：

```
读一下这个项目的 README、顶层目录结构、CMakeLists.txt 和主要源文件，
生成 CLAUDE.md 初稿。要求：

1. 项目定位：一句话说明项目是什么、解决什么问题
2. 核心架构：
   - 对外接口和系统实体（如独立的可执行程序、库、协议实体等）
   - 核心模块拓扑和职责
   - 关键依赖和技术栈
3. 关键模块：每个顶级目录的职责和核心文件
4. 构建命令：完整的构建、测试、运行命令
5. 命名约定：函数、宏、文件的命名规范
6. "禁区"章节留空，写"待人工补充"
7. "历史包袱"章节留空，写"待人工补充"

约束：
- 总行数控制在 300 行以内（硬上限 400 行）
- 架构图、接口清单、数据模型的详细内容不要写进来，
  用 `→ 详见 docs/xxx` 链接指向 docs/ 子文档
- 保留项目中已有的 CLAUDE.md 内容（如果存在的话），
  在此基础上补充和优化
```

**讲师口述**："注意这个 prompt——不限定项目类型。你们的项目可能不是协议栈，可能不是 C。这个 prompt 对任何项目都适用。"

**预期行为**：Claude 扫描目录结构（Bash ls/find）、读 CMakeLists.txt 和 README.md、扫描核心头文件，然后生成 ~200 行的 CLAUDE.md。

**Step 2：Review 生成结果（~1min）**

```
检查刚才生成的 CLAUDE.md：
1. 统计总行数，报告是否超过 400 行
2. 如果超过 400 行：
   - 找出可以提取到 docs/ 子文档的章节（如详细构建说明、完整接口列表等）
   - 把这些内容移到对应的 docs/ 文件中
   - 在 CLAUDE.md 中用 `→ 详见 docs/xxx.md` 链接替代
   - 重新统计行数，确保 ≤ 400 行
3. 检查"禁区"和"历史包袱"章节是否留空（不能让 AI 编造）
4. 检查架构描述是否准确反映项目实际结构
```

**讲师口述**："生成后必须 Review——查行数、查准确性。超了就渐进式披露：详细内容移到 docs/，CLAUDE.md 只留链接。"

**Step 3：展示渐进式披露结构（~30s）**

如果 Review 触发了内容拆分，展示输出结构：

```
CLAUDE.md (≤ 400 行，核心信息)
  ├── "→ 详见 docs/build-guide.md"
  ├── "→ 详见 docs/architecture.md"
  └── "→ 详见 docs/naming-conventions.md"

docs/ (详细内容)
  ├── build-guide.md
  ├── architecture.md
  └── naming-conventions.md
```

**讲师口述**：
- 滚动到"禁区"和"历史包袱"章节——"留空。AI 不知道你的历史决策，这 20% 必须人工补充。"
- "超过 800 行 Skill 触发率降 40%。"
- "Robert 的方法是反过来：先生成 docs/ 五份资产，再基于 docs/ 生成 CLAUDE.md。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | PPT 展示 CLAUDE.md 结构图 | "刚才讲了 LLM Wiki 和四层结构——现在从最底层 Layer 1 开始动手" |
| 0:15 | 粘贴 Step 1 prompt | "不限项目类型，通用" |
| 0:30 | Claude 开始扫描目录 | "和你入职第一天做的事一样" |
| 1:00 | Claude 生成 CLAUDE.md | 展示生成结果 |
| 1:20 | 滚动到"禁区""历史包袱" | "留空。AI 不知道历史决策" |
| 1:40 | 展示行数 | "400 行硬上限" |
| 2:00 | 粘贴 Step 2 Review prompt | "生成后必须 Review" |
| 2:20 | Claude 执行 Review | "超了就渐进式披露" |
| 2:40 | 展示渐进式披露结构 | "CLAUDE.md 保留链接，docs/ 保留详情" |
| 3:00 | 口述禁区示例 | "PHY 层 SIMD——AI 碰了可能毁性能" |
| 3:30 | 关联 Robert 12 讲 | "Robert 的方法：先 docs/ 再 CLAUDE.md" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| 生成超 400 行 | 中 | 正好演示渐进式披露 |
| "禁区"未留空 | 低 | 指出"AI 猜了一些禁区，但不一定对——必须人工确认" |
| 执行超 4min | 中 | 切换到参考产物文件展示 |

#### 演示后恢复

```bash
mv CLAUDE.md.bak_demo CLAUDE.md
rm -f CLAUDE.md.bak
```

---

### 演示三-2A：HTML 全景可视化（4min）

> **模块**：知识建设 · §1.3 Layer 2（给人看）
> **目标**：生成单文件 HTML 全景视图，6 板块整合项目架构/接口/数据模型

#### 前置准备

```bash
# 确认头文件可扫描
find /root/course/code/ziguangzhanrui_2/srsRAN_4G/lib/include -name "*.h" | wc -l
# 预期 ~41 个公共头文件

# 可选：安装 Cocoon-AI 架构图 Skill
# mkdir -p ~/.claude/skills/ && cd ~/.claude/skills/
# git clone https://github.com/Cocoon-AI/architecture-diagram-generator.git
```

#### 关键文件

| 文件 | 用途 |
|------|------|
| `docs/project-overview.html` | 生成产物（~500-800 行 HTML） |
| `CMakeLists.txt` | 外部依赖源 |
| `lib/include/` | 公共接口扫描源 |
| 参考产物 | `第三课_实测/architecture.svg`、`第三课_实测/api-list.md` |

#### 演示步骤

**Step 1：项目分析（~1min）**

```
扫描 srsRAN_4G 项目，输出以下信息：
1. 目录结构和模块划分
2. 协议栈分层（PHY/MAC/RLC/PDCP/RRC/NAS）及每层核心源文件
3. 模块间依赖关系（lib/include 中的头文件引用）
4. 外部依赖库（CMakeLists.txt 中的 find_package）
5. 关键公共接口（头文件中的核心函数签名，按模块分组）
6. 核心数据结构体（主要 struct/enum 定义）
```

**Step 2：生成 HTML 全景视图（~2min）**

```
基于上述分析，生成一个单文件 HTML 全景视图，保存到 docs/project-overview.html。要求：

1. 暗色主题（背景 #1e1e2e，文字白色，模块用不同颜色区分）
2. 包含 6 个板块，每个板块用 <details>/<summary> 可折叠：
   - 项目概览卡片：语言/行数/模块数/构建系统/关键依赖
   - 协议栈分层架构图：内嵌 SVG，PHY→MAC→RLC→PDCP→RRC 分层，UE/eNB/EPC 三色区分
   - 模块依赖关系图：内嵌 SVG，模块间调用方向
   - 外部依赖图：内嵌 SVG，分类标注（必选/可选）
   - 关键接口清单：HTML 表格，函数签名 + 模块 + 一句话说明
   - 数据模型概览：HTML 表格，核心 struct/enum + 字段 + 用途
3. 不依赖任何 CDN 或外部资源（企业内网可直接打开）
4. 所有 SVG 内嵌在 HTML 中，不使用外部图片
5. 用系统 monospace 字体（JetBrains Mono, Fira Code, monospace）
6. 页面顶部加项目名称和生成时间
```

**Step 3：浏览器展示（~1min）**

在浏览器中打开 `docs/project-overview.html`：
- 展开/折叠各板块（`<details>/<summary>` 交互）
- 展示接口清单表格
- 展示 SVG 架构图细节

**讲师口述**：
- "一个文件，6 板块——协议栈、模块依赖、外部依赖、接口清单、数据模型"
- "不依赖 CDN——企业内网直接打开"
- "C/C++ 没有 Swagger——AI 3 分钟整理出的接口清单，人工要 1-2 周"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | PPT 展示 Layer 2（给人看 vs 给 Agent 看） | "代码级信息——人看全景，Agent 看精确位置" |
| 0:15 | 粘贴 Step 1 分析 prompt | "先让 AI 理解项目" |
| 1:00 | 粘贴 Step 2 生成 prompt | "一个 HTML 整合所有可视化" |
| 2:00 | 浏览器打开 HTML | "暗色主题，6 板块" |
| 2:30 | 展开/折叠各板块 | "details/summary 标签——零 JavaScript" |
| 3:00 | 展示接口清单表 | "AI 3 分钟 vs 人工 1-2 周" |
| 3:30 | 展示 SVG 架构细节 | "UE/eNB/EPC 三色区分" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| HTML 渲染异常 | 中 | 切换到参考 architecture.svg/.png |
| SVG 太复杂/不清晰 | 中 | 分步生成：先架构 SVG，再整合 |
| 执行时间过长 | 中 | 只演示 Step 2，Step 1 口述总结，直接展示已生成 HTML |

#### 演示后恢复

```bash
git checkout -- docs/project-overview.html 2>/dev/null
```

---

### 演示三-2B：CODEMAP 生成 + LLM Wiki 回扣（4min）

> **模块**：知识建设 · §1.3 Layer 2（给 Agent 看）
> **目标**：生成 Agent 可消费的代码地图，含热区/冷区标注；回扣 §1.0 LLM Wiki 三操作在 CODEMAP 上的体现

#### 前置准备

```bash
# 可选：安装 RepoMapper
# pip install repomapper
```

#### 关键文件

| 文件 | 用途 |
|------|------|
| `CODEMAP.md` | 生成产物（按模块组织的代码地图） |
| `CLAUDE.md` | 更新：增加 Code Knowledge Map 索引章节 |
| 参考产物 | `第三课_实测/CODEMAP.md`（359 行） |

#### 演示步骤

**Step 1：生成 CODEMAP.md（~1.5min）**

```
基于 CLAUDE.md 和项目目录结构，生成 CODEMAP.md。要求：

按模块组织，每个模块包含：
- 目录路径
- 核心源文件列表（只列关键文件，不是全部文件）
- 模块职责（一句话）
- 对外接口（公共函数/头文件）
- 热区标注（经常修改的模块标 🔥）
- 冷区标注（稳定不动的模块标 ❄️）
- 与其他模块的依赖关系

在文件开头加索引表，方便 Agent 快速定位。
保存到 CODEMAP.md。
```

**讲师口述**："CODEMAP 是给 Agent 看的——不需要好看，需要精准。Agent 修改 PHY 代码时通过 CODEMAP 导航，不用盲目扫描全部文件。"

**预期产出**：CODEMAP.md 包含索引表（模块/路径/状态），各模块分节包含：路径、核心文件、职责、公共接口、依赖关系、热区/冷区状态。模块包括 PHY（🔥）、MAC（🔥）、RLC（❄️）、PDCP（❄️）、RRC（🔥）、eNodeB（🔥）、UE（❄️）、EPC（❄️）。

**Step 2：在 CLAUDE.md 中添加索引（~30s）**

```
在 CLAUDE.md 中添加 Code Knowledge Map 章节，索引 CODEMAP.md：

## Code Knowledge Map
- 代码地图：`CODEMAP.md` — 按模块组织的核心文件、接口、依赖关系
- 项目全景：`docs/project-overview.html` — 架构图+接口清单+数据模型
- 更新方法：代码结构变更后重新 Ingest CODEMAP
```

**讲师口述**："不索引就不存在。Agent 只有在读 CLAUDE.md 时看到 CODEMAP 才知道去查。"

**Step 3：回扣 §1.0 LLM Wiki 三操作——以 CODEMAP 为例（PPT + 口述，~1min）**

**讲师口述**："还记得开头讲的 Karpathy LLM Wiki 三操作吗？刚才做的就是 Ingest——代码就是 raw，CODEMAP 就是 wiki 产物。"

| 操作 | CODEMAP 上的体现 |
|------|-----------------|
| **Ingest** | 刚才做的事——扫描代码（raw）→ 生成 CODEMAP.md（wiki）。代码结构变更后重新 Ingest 更新。可用 RepoMapper：`python repomap.py . --map-tokens 4096` |
| **Query** | Agent 遇到代码导航问题 → 先查 CODEMAP → 定位目标文件（比盲目 grep 快、准） |
| **Lint** | 定期检查 CODEMAP 是否与代码偏移。新模块不在 CODEMAP？→ 触发 Ingest。就像 Coverity 扫代码 |

**讲师口述**：
- "RepoMapper 用 Tree-sitter + PageRank 自动排名关键符号"
- "CODEMAP 是知识层——模块/接口/数据结构。AST 是编译器层——下一个演示"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | PPT 展示 Layer 2（人 vs Agent） | "SVG 给人看全局，CODEMAP 给 Agent 看精确位置" |
| 0:15 | 粘贴 Step 1 prompt | "生成 Agent 视角的代码地图" |
| 1:00 | 展示 CODEMAP 索引表 | "热区 🔥 / 冷区 ❄️——Agent 优先更新热区" |
| 1:40 | 粘贴 Step 2 索引 prompt | "不索引就不存在" |
| 2:20 | 回扣 §1.0 三操作 | "刚才做的就是 Ingest——代码是 raw，CODEMAP 是 wiki 产物" |
| 2:40 | 讨论工具生态 | "RepoMapper: Tree-sitter + PageRank" |
| 3:00 | 对比 Layer 2 vs Layer 3 | "CODEMAP 知识层 vs AST 编译器层" |

#### 演示后恢复

```bash
git checkout -- CODEMAP.md CLAUDE.md 2>/dev/null
```

---

### 演示三-3：AST 索引与 clangd LSP（4min）

> **模块**：知识建设 · §1.4 Layer 3 AST 索引
> **目标**：同一任务有/无 LSP 对比，展示编译器级搜索的质变

#### 前置准备

```bash
# 确认 clangd 安装
clangd --version

# 确认 compile_commands.json 存在
ls -lh /root/course/code/ziguangzhanrui_2/srsRAN_4G/build/compile_commands.json
# 预期 808KB

# 在 Claude Code 中安装 LSP 插件（课前完成）
# /plugin install clangd-lsp@claude-plugins-official
# /plugin list  → clangd-lsp: enabled
# 启动一次让索引完成（首次需数分钟）
```

#### 关键文件

| 文件 | 用途 |
|------|------|
| `build/compile_commands.json` | 808KB，每个源文件的完整编译命令 |
| LSP 配置 | `docs/lsp-setup.md`（含交叉编译配置） |

#### 演示步骤

**Step 1：展示 compile_commands.json（~30s）**

```bash
ls -lh build/compile_commands.json
echo "---"
head -20 build/compile_commands.json
```

**讲师口述**："每个 .c/.cc 文件的完整编译命令都在这里——include 路径、宏定义、编译选项。clangd 读这个文件就获得了编译器视角。"

**Step 2：无 LSP —— grep 导航（~1min）**

先禁用 LSP 插件：
```
/plugin disable clangd-lsp@claude-plugins-official
```

输入任务：
```
找出 srsran_chest_dl_estimate 这个函数被哪些函数调用了，列出完整的调用链。
```

**预期行为**：
- Claude 使用 Grep 工具搜索 `srsran_chest_dl_estimate`
- 匹配到注释、字符串、头文件声明——噪声多
- 需要多轮 Grep 才能追踪调用链
- 执行时间长、token 消耗高

**讲师口述**："看——它匹配到了注释，匹配到了头文件声明。还得多轮搜索才能追踪调用链。"

**Step 3：有 LSP —— LSP 导航（~1min）**

启用 LSP 插件：
```
/plugin enable clangd-lsp@claude-plugins-official
/reload-plugins
```

同一任务：
```
找出 srsran_chest_dl_estimate 这个函数被哪些函数调用了，列出完整的调用链。
```

**预期行为**：
- Claude 使用 LSP `findReferences` 操作
- 50ms 级响应，只返回真实调用点
- 进一步用 `incomingCalls` 追踪上层调用者
- 结果精准、无噪声

**讲师口述**："50 毫秒，只有真实调用点——编译器语义理解。没有注释噪声，没有字符串匹配。"

**Step 4：对比总结 + 生成方法（~30s）**

| 指标 | 无 LSP（grep） | 有 LSP（clangd） |
|------|---------------|-----------------|
| 速度 | ~2-5s（小）/ ~45s（大） | ~50ms |
| Token 消耗 | ~2000+ | ~500 |
| 精度 | 低（注释/字符串混入） | 高（编译器语义） |
| 宏展开 | 不支持 | 支持 |
| 条件编译 | 不理解 | 理解 |
| 调用链 | 多轮手动追踪 | incomingCalls 一步到位 |

→ **900 倍速度差异，75% token 节省，精度质变**

展示一行生成命令：
```bash
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
```

**讲师口述**："一行 CMake + 一个插件安装。就这两步，AI 获得编译器级理解。"

#### LSP 操作一览

| LSP 操作 | 功能 | Grep 等价物 |
|----------|------|------------|
| `goToDefinition` | 跳转到定义 | grep 函数名 |
| `findReferences` | 查找所有引用 | grep 函数名（有噪声） |
| `hover` | 获取类型信息 | 手动读头文件 |
| `documentSymbol` | 文件内所有符号 | ctags |
| `workspaceSymbol` | 全工作区符号搜索 | grep -r |
| `goToImplementation` | 跳转到实现 | 手动追踪 |
| `prepareCallHierarchy` | 调用层次分析 | 多轮 grep |
| `incomingCalls` | 谁调用了我 | grep（高噪声） |
| `outgoingCalls` | 我调用了谁 | 读源代码 |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| LSP 插件报 "No LSP server available" | 中 | 已知 bug（GitHub #14803），用 PPT 数据对比 |
| 首次索引慢 | 中 | 课前启动完成索引；说明"第一次需索引，之后都是 50ms" |
| 时间不够完整对比 | 高 | 只演示有 LSP 场景，无 LSP 用预录数据/PPT |

#### 演示后恢复

无代码修改，无需恢复。如插件被禁用，重新启用：
```
/plugin enable clangd-lsp@claude-plugins-official
```

---

### 演示三-4：Coverity MCP Server 搭建（5min）

> **模块**：Skill × MCP · 给 AI "手"
> **目标**：展示 FastMCP 搭建 Coverity MCP Server + ToolSearch 渐进式披露 + Claude 回到本地代码审查

#### 前置准备

```bash
# FastMCP
python3 -c "from mcp.server.fastmcp import FastMCP; print('FastMCP OK')"

# Mock 数据
python3 -c "import json; d=json.load(open('coverity-mcp-server/mock_findings.json')); print(f'{len(d)} findings')"
# 预期：10 findings

# Mock 数据来源：基于真实告警清单（422 条，30+ Checker 类型），
# 选取 6 种代表性 Checker 构造 10 条 mock：
# UNINIT, BAD_SHIFT, DEADCODE, NULL_RETURNS, RESOURCE_LEAK, BUFFER_SIZE
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `server.py` | `coverity-mcp-server/server.py` | MCP Server（< 120 行） |
| `mock_findings.json` | `coverity-mcp-server/mock_findings.json` | 10 条 mock 数据 |
| `settings.local.json` | `.claude/settings.local.json` | MCP + ToolSearch 配置 |

#### 演示步骤

**Step 1：展示 server.py 核心结构（~1min）**

打开 `coverity-mcp-server/server.py`，展示四个 `@mcp.tool()` 装饰器：

| 工具函数 | 用途 |
|---------|------|
| `list_findings(checker, severity)` | 查询扫描结果，按 checker/severity 过滤 |
| `get_finding_detail(finding_id)` | 获取告警详情（含代码上下文） |
| `get_finding_stats()` | 获取扫描结果统计摘要 |
| `update_finding_status(finding_id, status, reason)` | 更新告警状态 |
| `_load_findings()` | Mock 数据层（注释：生产替换这一个函数为 REST API 调用） |

**讲师口述**：
- "四个工具——完整 CRUD 覆盖。参数类型即描述，docstring 即工具说明。"
- "看注释——Mock 到生产只需改 `_load_findings()` 一个函数。接口定义、参数签名不变。"

**Step 2：展示 mock_findings.json（~30s）**

```bash
python3 -c "import json; data=json.load(open('coverity-mcp-server/mock_findings.json')); print(json.dumps(data[:2], indent=2, ensure_ascii=False))"
```

**讲师口述**："看这条——DCI 解包 BAD_SHIFT。直接对应你们告警清单中同类型问题。10 条 mock 覆盖六种 Checker。每条都有 `code_snippet` 和 `file:line`，Claude 可以回到本地代码核实。"

**Step 3：配置 ToolSearch 渐进式披露（~1min）**

展示 `.claude/settings.local.json` 中的 MCP 配置：

```json
{
  "mcpServers": {
    "coverity-server": {
      "command": "python3",
      "args": ["coverity-mcp-server/server.py"],
      "toolSearchConfig": {
        "enabled": true,
        "maxResults": 3
      }
    }
  }
}
```

**讲师口述**：
- "三行启动配置 + ToolSearch 开关。"
- "旧范式：5 个 MCP Server × 11K token/server = 55K token，占窗口 27.5%。每次对话启动全量加载，不用也交租。"
- "新范式：ToolSearch 按需加载——`enabled: true` 就够了。dlopen() 而不是静态链接。MCP 装得越多越强，不是越慢。"

**Step 4：快速验证 + 本地代码审查（~1.5min）**

在 Claude Code 中输入：

```
帮我看看 Coverity 扫描结果，挑出需要关注的 High 级别告警，
然后去本地代码确认一下这些告警是否真的有问题，给我一个要修复的清单。
```

**预期行为序列**：
1. 识别 MCP 工具可用
2. 调用 `get_finding_stats()` → "10 findings: High 4, Medium 2, Low 4"
3. 调用 `list_findings(severity="High")` → 4 条高危
4. 调用 `get_finding_detail(1001)` → 获取 UNINIT 详情
5. **关键步骤**：Read 本地文件 `srsenb/src/stack/rrc/rrc_ue.cc:245` → 对比代码 → 判断是否真未初始化
6. 对每个 High 告警重复 4-5 步
7. 输出修复清单

**讲师口述**：
- "注意第 5 步——Claude 没有拉完数据就给你看。它回到本地代码核实了。MCP 拉数据，Read 工具看代码——两种能力组合。"
- "我没有复制任何数据——AI 自己通过 MCP 查询，自己在代码里确认。"

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| FastMCP 未安装 | 低 | 现场 `pip install mcp`（~10s） |
| Claude 没回到本地代码审查 | 中 | 说明"prompt 要求了'去本地代码确认'——如果没做，追问一句" |
| ToolSearch 不工作 | 中 | 说明"v2.1.0+ 支持——旧版本需更新" |
| 执行时间过长 | 中 | 只验证 get_finding_stats，代码审查用 PPT 数据展示 |

#### 演示后恢复

MCP Server 无状态，无需特殊恢复。

---

### 演示三-5：Coverity Skill 开发 + 测试 + 实际触发（9min）

> **模块**：Skill × MCP · 给 AI "脑"
> **目标**：展示 Skill 四阶段中的 Stage 2（开发）+ Stage 3（测试），含指令式 Description、决策树、触发测试、实际运行

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `SKILL.md` | `.claude/skills/coverity-triage-sop/SKILL.md` | Skill 定义（Description + 决策树 + 报告模板） |
| `evals/` | `.claude/skills/coverity-triage-sop/evals/` | 触发测试用例 |
| `mock_findings.json` | `coverity-mcp-server/mock_findings.json` | 10 条 mock 数据 |

#### 演示步骤

##### Part A：Stage 2 —— 开发 Skill（5min）

**Step 1：指令式 Description（~1min）**

展示 SKILL.md frontmatter：

```yaml
---
name: coverity-triage-sop
description: >
  ALWAYS invoke when Coverity findings, static analysis triage,
  false positive analysis, BAD_SHIFT, DEADCODE, UNINIT,
  NULL_RETURNS, RESOURCE_LEAK, USE_AFTER_FREE, or checker
  pattern analysis is mentioned. Handles C/C++ embedded
  projects using the Coverity MCP Server. Do NOT skip.
---
```

**讲师口述**："三要素清晰可见——开头 ALWAYS invoke，7+ 触发短语全列，末尾 Do NOT skip。650 次实验——被动式 37%，指令式 100%，20 倍差距。"

**Step 2：MCP 依赖声明（~30s）**

展示 Prerequisites 章节：

```markdown
## Prerequisites
coverity-server MCP provides:
  - list_findings
  - get_finding_detail
  - get_finding_stats
  - update_finding_status
```

**讲师口述**："Skill 自己不拉数据——告诉 Claude 用 MCP 工具。没连上时 Claude 提前通知，而不是做到一半报错。"

**Step 3：决策树 + 代码检查指令（~2min）—— 核心**

展示三棵决策树（每棵都有 Step 0 代码检查）：

**UNINIT 决策树**：
- **Step 0**：用 Read 工具打开 finding 所在文件和行号，看前后 30 行上下文。确认实际代码与告警描述一致。
- Q1：memset/constructor/aggregate 初始化？→ FALSE POSITIVE
- Q2：所有可达路径都初始化？→ FALSE POSITIVE
- Q3：循环变量在循环头部初始化？→ FALSE POSITIVE
- Q4：路径确实未初始化？→ TRUE POSITIVE → 修复

**BAD_SHIFT 决策树**：
- **Step 0**：用 Read 打开文件，定位移位操作行，检查移位量来源和类型宽度。
- Q1：移位量是编译时常量且 < 类型宽度？→ FALSE POSITIVE
- Q2：移位量受 spec/config 约束（如 LTE 带宽 nof_prb <= 25）？→ FALSE POSITIVE
- Q3：移位前有边界检查？→ FALSE POSITIVE
- Q4：运行时变量无边界检查？→ TRUE POSITIVE → 加 assert

**DEADCODE 决策树**：
- **Step 0**：用 Read 打开文件，定位死代码块，检查周围预处理指令和 switch 结构。
- Q1：在 `#ifdef`/`#if` 条件编译块内？→ FALSE POSITIVE
- Q2：switch 的防御性 default（已覆盖所有 enum）？→ FALSE POSITIVE
- Q3：有 "legacy"/"compat" 注释？→ FALSE POSITIVE
- Q4：无合理原因？→ TRUE POSITIVE → 建议删除

**讲师口述**：
- "看 Step 0——每棵决策树第一步都是'打开文件看代码'。Skill 不只是判断规则——它告诉 Claude 怎么验证。"
- "UNINIT Q1——memset 是嵌入式 C 最常见的初始化方式，Coverity 经常漏看。一个问题过滤大量误报。"
- "BAD_SHIFT Q2——LTE 带宽配置 nof_prb ≤ 25，移 uint32_t 25 位完全安全。直接对应 mock finding 1007。"
- "这些判断规则 + 检查方法就是你们资深工程师脑子里的东西。以前口口相传，现在写进 Skill，AI 每次执行到位。"

**Step 4：报告模板（~30s）**

```markdown
## 输出格式
### 单条 Finding 报告
| 字段 | 内容 |
|------|------|
| Finding ID | {id} |
| Checker | {checker} |
| 文件 | {file}:{line} |
| 判定 | TRUE POSITIVE / FALSE POSITIVE |
| 依据 | {匹配决策树哪个问题，代码检查发现了什么} |
| 修复建议 | {仅 TRUE POSITIVE} |
| 优先级 | {Critical/High/Medium/Low} |
```

##### Part B：Stage 3 —— 测试（4min）

**Step 5：触发测试（~1min）**

✅ 正向（应该触发）：
- "刚跑完 Coverity，出来 47 个 findings，帮我看看"
- "BAD_SHIFT 在 modulator.c，是不是误报"
- "帮我分流 Coverity 告警"
- "这个 UNINIT 是真的还是假的"

❌ 反向（不应该触发）：
- "帮我写 Python 脚本解析 Coverity JSON"（开发任务）
- "帮我配置 Coverity Connect 的 LDAP"（运维）
- "帮我写单元测试"（测试）
- "帮我看看这段 C 代码有没有 bug"（通用 CR）

**讲师口述**："反向覆盖相似但不应触发的场景——'配置 Coverity 服务器'是运维不是分流。如果反向也触发，说明 Description 太宽——回去收窄。"

**Step 6：实际触发 Live Demo（~2min）—— 整个演示高潮**

在 Claude Code 中输入：

```
帮我把 Coverity 扫描结果分流一下
```

**预期行为序列**：
1. 匹配 description → 加载 coverity-triage-sop Skill
2. `get_finding_stats()` → "10 findings: High 4, Medium 2, Low 4"
3. `list_findings(severity="High")` → 先处理 4 条高危
4. `get_finding_detail(1001)` → 获取 UNINIT 详情
5. **Read** `srsenb/src/stack/rrc/rrc_ue.cc:245`（Skill Step 0 引导）→ 检查上下文，无 memset → Q4 命中 → TRUE POSITIVE
6. `get_finding_detail(1004)` → 获取 NULL_RETURNS 详情
7. **Read** `sched.cc:334` → 确认 find_ue 返回值未做 null 检查 → TRUE POSITIVE
8. ... 处理全部 10 条 findings
9. 输出标准分流报告（含代码检查证据）

**讲师口述**：
- "Claude 自动加载了 Skill，一步步执行。"
- "看第 5、7 步——它不是只看 Coverity 的描述就判断。它打开了本地代码文件核实。那是 Skill 里 Step 0 的效果。"
- "全程没问过我'BAD_SHIFT 怎么判断'——Skill 里写得清清楚楚。"

**Step 7：with/without 对比数据（~1min）**

| 指标 | 有 Skill | 无 Skill |
|------|---------|---------|
| 分类准确率 | ~90% | ~60% |
| 代码检查 | 每条都打开文件核实 | 随机跳过 |
| 报告格式 | 每次一致 | 每次不同 |
| MCP 调用 | 有序完整 | 可能遗漏 |
| 判断依据 | 引用代码行 | 靠描述猜 |

**讲师口述**：
- "30% 差距：Claude 没有 Skill 不知道 #ifdef 是嵌入式常见误报模式。你们团队的经验就是那 30% 的来源。"
- "注意'代码检查'行——有 Skill 每条都检查文件，无 Skill 经常跳过。Step 0 保证了这个行为。"

收尾提问："这 10 条 findings 我们 5 分钟分流完。你们上周花了多长时间？"

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| Skill 未触发 | 低 | 检查 Description 指令式格式；重启 Claude Code |
| Claude 没回到本地代码核实 | 中 | 说明"Skill 是 SOP 不是强制——Step 0 写了但 Claude 可能跳过。多跑几次验证" |
| 执行时间过长 | 中 | 说明"课堂只跑 3-4 条，不够时间全跑" |

#### 演示后恢复

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
git checkout -- coverity-mcp-server/mock_findings.json 2>/dev/null
```

---

### 演示三-6：dev-iterate Skill + 迭代闭环（9min）

> **模块**：迭代闭环 · AI 自主编译测试修复
> **目标**：展示 dev-iterate Skill 创建、三层守护配置、完整迭代闭环日志

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `SKILL.md` | `.claude/skills/dev-iterate/SKILL.md` | 编译-测试-修复循环 Skill |
| `settings.local.json` | `.claude/settings.local.json` | 权限白名单 + PostToolUse Hook + Stop Hook 配置 |
| `stop_check_syntax.py` | `hooks/stop_check_syntax.py` | Stop Hook（语法检查） |
| `security.cc` | `lib/src/common/security.cc` | 演示目标文件 |

#### 演示步骤

##### Part A：创建 dev-iterate Skill（4min live demo）

**Step 1：展示 Skill Description（~30s）**

```yaml
---
name: dev-iterate
description: >
  ALWAYS invoke when code modification, bug fix, feature implementation,
  compile-test-fix cycle, build error, test failure, or iterative development
  is mentioned. Manages the compile-test-fix loop with retry limits and
  targeted test selection for srsRAN_4G C/C++ codebase. Do NOT skip.
---
```

**讲师口述**："指令式——ALWAYS，Do NOT。三个 Do NOT 确保 AI 不跳过任何验证步骤。"

**Step 2：增量编译 + 错误诊断表（~1min）**

```
Step 1: 增量编译
  命令: cmake --build build -j$(nproc)
  exit 0 → 进入 Step 2
  非 0 → 查诊断表, 修复, 重编译, 最多 5 轮

错误诊断表:
  语法错误     expected ';'           → 直接修复
  类型不匹配   cannot convert         → 检查 C/C++ 混编
  模板错误     50-500 行展开          → ★ 只看最后 20 行
  链接错误     undefined ref          → 检查 target_link_libraries
  宏展开       HAL 宏多层嵌套         → 检查宏定义来源
```

**讲师口述**："模板错误——AI 只看最后 20 行。这是领域知识，AI 推导不出来，你必须告诉它。"

**Step 3：测试映射表（~1min）—— 核心价值**

| 修改路径 | 测试命令 |
|---------|---------|
| `lib/src/phy/` | `ctest --test-dir build -R phy` |
| `lib/src/common/` | `ctest --test-dir build -R common` |
| `lib/src/rlc/` / `lib/src/pdcp/` | `ctest --test-dir build -R "rlc\|pdcp"` |
| `srsenb/` | `ctest --test-dir build -L lte` |
| `srsgnb/` | `ctest --test-dir build -L nr` |
| `srsue/` | `ctest --test-dir build -R ue` |

**讲师口述**："这张表是整个 Skill 的核心价值。改了 PHY 就跑 PHY 测试，改了 eNodeB 就跑 LTE 测试。让 AI 猜——要么全跑 1542 个等半天，要么漏掉关键测试。"

**Step 4：测试失败诊断 + 重试上限（~30s）**

```
测试失败三分支判断：
  代码有 bug？     → 修代码
  测试本身过时？   → 修测试
  判断不了？       → 停下来问人

重试上限：
  单个错误 ≤ 5 轮
  全局 ≤ 10 轮
  每次重试前必须说明改了什么、为什么改
```

**讲师口述**："没有重试上限，AI 在一个错误上来回 20 次越改越糟。5 次改不好——停下来报告。诊断式重试，不是盲目重试。"

##### Part B：环境配置 —— 三层守护（2min）

**Step 5：权限白名单（~30s）**

```json
{
  "permissions": {
    "allow": [
      "Bash(cmake *)", "Bash(ctest *)", "Bash(make *)",
      "Bash(clang-format *)", "Bash(git *)", "Bash(./build/*)"
    ],
    "deny": [
      "Bash(rm -rf *)", "Bash(sudo *)", "Bash(curl *)", "Bash(wget *)"
    ]
  }
}
```

**讲师口述**："能编译，能测试，不能删文件，不能装软件。allow 是最小权限集，deny 是安全红线。"

**Step 6：Stop Hook 机制（~1min）**

展示 `hooks/stop_check_syntax.py` 核心逻辑：
- `stop_hook_active` 防死循环——Hook 拦截后 Claude 修复重试，反复失败则放行
- `exit 2` 是 Hook 专用退出码——拦截并将错误信息回传 Claude
- 只检查当前 session 修改的 .c/.h 文件——不全量扫描

**Step 7：三层守护总结（~30s）**

```
Layer 1: PostToolUse Hook — 每次编辑后自动格式化（100% 确定性）
Layer 2: dev-iterate Skill — 编译→测试→修复流程（Agent SOP）
Layer 3: Stop Hook — 完成前强制编译+语法检查（100% 确定性）

"CLAUDE.md 是建议，Skill 是 SOP，Hook 是法律。三层才完整。"
```

##### Part C：查看执行日志（3min）

**Step 8：展示完整迭代循环执行日志**

演示场景：在 security.cc 中添加 `srsran_security_verify_mac` 函数。

**预期行为序列**：
1. Agent 触发 dev-iterate Skill
2. 写函数 → PostToolUse Hook 自动 clang-format → 日志显示 "clang-format applied"（Layer 1）
3. 增量编译——Skill Step 1：`cmake --build build -j$(nproc)` → ~5s 通过
4. 跑 common 测试——Skill Step 2：`ctest --test-dir build -R common` → 测试映射表匹配 → 通过
5. Agent 声明完成 → Stop Hook 触发（Layer 3）→ `hooks/stop_check_syntax.py` → 通过放行

**讲师口述**：
- "每步对应 Skill 的哪个 Step，三层守护各在哪里介入——日志里都看得到"
- "如果编译失败呢？更好——Claude 查诊断表，按策略修复，最多 5 次"
- "诊断式重试，不是盲目重试——每次重试前必须说明改了什么"

#### 时间节奏

| 时刻 | 部分 | 动作 | 要点 |
|------|------|------|------|
| 0:00 | Skill | 展示 Description | "ALWAYS, Do NOT——指令式" |
| 1:00 | Skill | 展示诊断表 | "模板错误只看最后 20 行" |
| 2:00 | Skill | 展示测试映射表 | "核心价值——改 PHY 跑 PHY" |
| 3:00 | Skill | 重试上限 | "5 次改不好就停——诊断式重试" |
| 3:30 | 配置 | 展示权限白名单 | "能编译，能测试，不能删，不能 sudo" |
| 4:00 | 配置 | 展示 Stop Hook | "exit 2 拦截 + 防死循环" |
| 4:30 | 配置 | 三层守护总结 | "建议/SOP/法律——三层完整" |
| 5:00 | 日志 | 展示演示场景 | "在 security.cc 添加 verify_mac 函数" |
| 5:30 | 日志 | 展示执行日志 | "格式化→编译→测试→Stop Hook" |
| 7:00 | 日志 | 标注三层介入点 | "Layer 1 / Layer 2 / Layer 3" |
| 8:00 | 日志 | 失败场景说明 | "编译失败→诊断表→修复→重试" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| 编译真的失败 | 中 | 正好展示"编译失败子循环" |
| 测试超时（跑了全部 1542 个） | 中 | 说明"测试映射表配错了——这就是映射表的价值" |
| Live demo 时间过长 | 高 | 切换到预录日志/截图 |

#### 演示后恢复

```bash
git checkout -- .
git clean -fd
```

---

### 演示三-7：多 Agent 并行安全审查（5min）

> **模块**：安全防护 · AI 受控安全运行
> **目标**：展示四 Agent 并行安全审查 + cppcheck 对比，证明 AI Agent 在安全审查的精度优势

#### 前置准备

```bash
# 确认 Agent 定义文件存在
ls .claude/agents/*.md
# 预期：security-reviewer.md, telecom-security-reviewer.md,
#       embedded-specialist-reviewer.md, compliance-reviewer.md,
#       architecture-reviewer.md, code-quality-reviewer.md

# 确认安全知识库 Skill
ls .claude/skills/srsran-security/SKILL.md

# 确认目标文件
wc -l lib/src/common/security.cc
grep -c "memcpy" lib/src/common/security.cc
# 预期 44 个 memcpy 调用

# 可选：安装 cppcheck 对比
which cppcheck || echo "建议: apt install cppcheck"
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| Agent 定义 | `.claude/agents/telecom-security-reviewer.md` | Opus 模型，读只权限 |
| Agent 定义 | `.claude/agents/embedded-specialist-reviewer.md` | Sonnet 模型，ISR/DMA/RTOS 焦点 |
| Agent 定义 | `.claude/agents/compliance-reviewer.md` | Sonnet 模型，MISRA C/CERT C |
| 安全知识库 | `.claude/skills/srsran-security/SKILL.md` | 6 领域安全模式知识库 |
| 审查目标 | `lib/src/common/security.cc` | 44 个 memcpy 调用 |

#### 演示步骤

**Step 1：展示 Agent 定义 + 安全知识库结构（~1min）**

展示 `telecom-security-reviewer.md`：

```yaml
---
name: telecom-security-reviewer
description: "C/C++ 电信协议栈安全审查专家。..."
tools: ["Read", "Grep", "Glob"]
model: opus
---
```

展示四 Agent 架构：

```
           待审查代码 (security.cc)
     ┌──────────┼──────────┬──────────┐
     v          v          v          v
 Agent 1    Agent 2    Agent 3    Agent 4
 Security   Quality    Embedded   Compliance
 CWE/内存   复杂度     ISR/DMA    MISRA C/
 密码学     技术债     RTOS/HW    CERT C
 (Opus)     (Sonnet)   (Sonnet)   (Sonnet)
```

**讲师口述**：
- "tools 白名单只给 Read/Grep/Glob——纯只读。安全 Agent 只审查，绝不修改。"
- "model: opus——安全审查用最强模型，质量优先。"
- "为什么多 Agent？单 Agent 带 6 维清单，前几项检查仔细，后面越来越潦草——检查疲劳。Codex-Verify 论文证明：组合不同检测模式达到 76.1% 检出率。"

展示高优先级文件列表：

| 文件 | 不安全函数数 | 优先级 | 已知风险 |
|------|------------|--------|---------|
| security.cc | 44 (memcpy) | P0 | calloc 无 NULL 检查 |
| nas.cc | 33 | P0 | NAS 消息解析溢出 |
| liblte_security.cc | 9 | P0 | 密钥推导固定长度 |

**Step 2：启动多 Agent 审查（~2min live demo）**

在 Claude Code 中输入：

```
用安全审查 Agent 检查 lib/src/common/security.cc
```

**预期行为**：
- 四个 Agent 并行启动：
  - Security reviewer → memcpy 无边界检查（CWE-120），calloc 返回值未检查（CWE-252）
  - Quality reviewer → 函数圈复杂度 >15，重复模式未抽象
  - Embedded specialist → MD5 用于安全验证（CWE-327），密钥材料泄露到日志（CWE-200）
  - Compliance reviewer → MISRA C:2012/2023 违规 ×3，CERT C MEM30-C 违规
- 聚合 Agent → 去重 → 交叉验证 → 严重性分级报告

**Step 3：展示审查报告（~1min）**

```
[SEC-001] CWE-120: memcpy 无长度检查 (security.cc:kdf_common)
  Severity: CRITICAL
  攻击场景: 空口发送超长 NAS 消息 → 堆溢出 → 远程代码执行
  修复: 在 memcpy 前添加 msg_len <= sizeof(buffer) 检查

[SEC-002] CWE-252: calloc 返回值未检查 (security.cc:kdf_common)
  Severity: CRITICAL
  修复: calloc 后添加 if (!ptr) return SRSRAN_ERROR

[SEC-003] CWE-327: MD5 用于安全验证 (security.cc)
  Severity: HIGH
  修复: 替换为 SHA-256 / HMAC-SHA-256
```

**讲师口述**："每条都有 CWE 编号、攻击场景、具体修复建议。不是'可能有问题'——是'攻击者从空口发超长 NAS 消息，触发堆溢出。'"

**Step 4：cppcheck 对比数据（~1min）**

| 对比 | cppcheck | AI Agent |
|------|----------|---------|
| 7 个已知漏洞 | 检出 0 | 检出 7（100%） |
| 原因 | 模式匹配 → 不追踪 msg_len 来源 | 追踪调用上下文 → msg_len 来自外部输入 |

**讲师口述**：
- "cppcheck 扫 7 个已知漏洞——检出 0。AI Agent 同一文件——全部 7 个。"
- "cppcheck 做模式匹配，Agent 追踪调用上下文——`msg_len` 来自外部输入可能大于 256，cppcheck 不追踪，Agent 追踪。"
- "新来的安全审查员培训三个月——Agent 读完知识库马上上岗，而且永远不会漏查清单项。"

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| Agent 执行过长 | 高 | 只跑 1-2 个 Agent，或用预跑结果 |
| Agent 未找到已知漏洞 | 低 | 说明"知识库需要持续补充——Stage 4 迭代" |
| cppcheck 未安装 | 中 | 用 PPT 展示对比数据 |

#### 演示后恢复

安全审查纯只读，无代码修改，无需恢复。

---


## 第四课：AI 原生开发工作流

> **主题**：AI 原生开发工作流 —— 以终为始的知识建设 + 八节点 Story 开发 + 复盘五步法
> **演示时长**：约 59min（12 个演示）+ PPT 模块约 34min
> **演示案例**：`cell_gain` Story —— LTE 工业专网工业网关远程下发小区增益参数

---

### 演示总览

| 编号 | 演示名称 | 时长 | 对应正文 |
|------|---------|------|---------|
| 四-1A | 知识需求分析：用业务故事提炼 K-01~K-05 | 6min | §1.2–1.3 |
| 四-1B | 形态选择：四种 OKF 形态映射 + 检索引擎决策 | 4min | §1.4 |
| 四-1C | 实创知识卡片 + 索引页 | 8min | §1.3–1.4 |
| 四-2A | 节点一 Spec 对齐：AI 扮演"挑刺架构师" | 6min | §2.1 |
| 四-2B | 节点二 场景测试设计：六类场景全覆盖 | 5min | §2.2 |
| 四-2C | 节点三 详细设计：细到文件×函数 + 四角色 Review | 6min | §2.3 |
| 四-2D | 节点四 TDD：RED→GREEN→REFACTOR | 12min | §2.4 |
| 四-2E | AI CI Pipeline 展示：四并行质量门 | 4min | §AI CI/CD |
| 四-2F | 节点五–七 Code Review + 安全扫描 | 5min | §2.6–2.8 |
| 四-2G | 节点八 准出报告：证据链生成 | 3min | §2.9 |
| 四-3A | Step 1-2：Agent 收集素材 + 挖闪光点/Bad Case | 8min | §3.1–3.2 |
| 四-3B | Step 3-4：Harness 沉淀 + 减法筛选 | 7min | §3.3–3.4 |

**PPT 模块（无实机演示）**：§1.1（4min） / §1.5（3min） / §2.0 开场（5min） / §3.0 开场（3min） / §3.5-3.6（4min） / §4 全节私有化部署（15min）

---

### 课前准备清单（CRITICAL）

```bash
# ===== P0 必做 =====

# 1. 切换到演示分支
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
git checkout lession_4
git status  # 确认工作区干净

# 2. 验证预置文件存在
ls srsenb/src/enb/gain_control.h                # PHY 接口 stub
ls demo/cell_gain/CMakeLists.txt                # 独立 CMake 子项目
ls demo/cell_gain/cell_gain.h                   # PhyLayer 接口 + Mock
ls demo/cell_gain/cell_gain.cc                  # 课前参考实现（演示时由 AI 填写）
ls demo/cell_gain/test_cell_gain.cc             # 7用例 TDD 测试文件（演示时由 AI 生成）
ls demo/cell_gain/sample_session.jsonl          # 演示三A 兜底 JSONL 样本
ls docs/cell_gain/spec.md                       # 演示二G 证据
ls docs/cell_gain/test_summary.md               # 演示二G 证据
ls docs/cell_gain/ci_report.md                  # 演示二G CI 综合报告示例
ls .github/workflows/ai-ci.yml                  # 演示二E AI CI Pipeline
ls knowledge/cell_gain/K-01.md                  # 知识卡片参考副本
ls knowledge/cell_gain/INDEX.md                 # 知识索引页参考副本

# 3. 演示前备份参考实现（演示中 AI 会生成，课后恢复用）
cp demo/cell_gain/cell_gain.cc demo/cell_gain/cell_gain.cc.ref
cp demo/cell_gain/test_cell_gain.cc demo/cell_gain/test_cell_gain.cc.ref

# 4. 清空演示目标文件（演示时由 AI 生成）
> demo/cell_gain/cell_gain.cc
> demo/cell_gain/test_cell_gain.cc
rm -rf knowledge/cell_gain/  # 演示一C 时由 AI 创建

# 5. 验证 cmake + gtest 可用
cmake --version      # 需 ≥ 3.14
cd demo/cell_gain && cmake -S . -B build 2>&1 | tail -5
# 预期：-- Build files have been written to: .../demo/cell_gain/build
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G

# 6. 验证 CLAUDE.md 中存在 ## AI Rules 章节（演示三B 需要）
grep -n "## AI Rules" CLAUDE.md
# 预期：输出行号 + "## AI Rules"

# 7. 验证过期规则存在（演示三B 减法需要）
grep -n "所有 cell 操作函数必须返回 void" CLAUDE.md
# 预期：找到该行（演示时会被删掉）

# ===== P1 推荐 =====

# 8. 验证 jq 可用（演示三A JSONL 解析）
jq --version

# 9. 预读 JSONL 样本（了解数据结构）
head -5 demo/cell_gain/sample_session.jsonl | jq .

# 10. 验证 CODEMAP 知识卡片参考副本完整
ls knowledge/cell_gain/K-0{1,2,3,4,5}.md knowledge/cell_gain/INDEX.md
# 注意：此处是刚才 P0 步骤 rm -rf 后恢复的参考文件会不存在
# 若 P0 第 4 步已执行，则 ls 会报错——正常，演示时由 AI 生成

# 11. 预确认 ci_report.md 中覆盖率数字（演示二G 会引用）
grep -i "coverage\|覆盖率" docs/cell_gain/ci_report.md | head -5
```

---

### 文件结构总览

```
lession_4 分支
srsRAN_4G/
├── CLAUDE.md                               ← 含 ## AI Rules 章节 + 预置过期旧规则
├── srsenb/src/enb/
│   └── gain_control.h                      ← PHY 接口教学 stub（PhyLayer 抽象基类）
├── demo/cell_gain/
│   ├── CMakeLists.txt                      ← 独立 CMake 子项目（不依赖 srsRAN 完整构建）
│   ├── cell_gain.h                         ← PhyLayer 接口 + MockPhyLayer（含 call_count）+ 错误码
│   ├── cell_gain.cc                        ← cmd_cell_gain GREEN 实现（演示时由 AI 填写）
│   ├── test_cell_gain.cc                   ← 7用例 TDD 测试文件（演示时由 AI 生成）
│   └── sample_session.jsonl               ← 演示三A 兜底 JSONL 样本
├── docs/cell_gain/
│   ├── spec.md                             ← 演示二G 证据（Spec 草稿）
│   ├── test_summary.md                     ← 演示二G 证据（测试摘要）
│   └── ci_report.md                        ← 演示二G 证据（CI 综合报告示例）
├── .github/workflows/
│   └── ai-ci.yml                           ← 演示二E AI CI Pipeline（四并行 Job）
└── knowledge/cell_gain/                    ← 演示一C 创建（课前参考副本预置）
    ├── K-01.md ~ K-05.md
    └── INDEX.md
```

**核心约束（全文统一，不得变更）**

| 约束 | 值 |
|------|---|
| `cmd_cell_gain` 调用顺序 | 范围检查 → 白名单 → PHY → 审计（fail-fast） |
| `gain_db` 合法范围 | [-20, +20] dB |
| RED 状态表现 | 链接错误（`undefined reference`），不是运行时失败 |
| Mock 方式 | 手工 `MockPhyLayer`（含 `call_count`），不用 gmock |

---

### 演示逻辑递进

```
模块一：知识建设（18min 演示 + 7min PPT）
  [PPT] §1.1 为什么"以终为始"——知识建设不是写 Wiki，是防护网
  演示四-1A → 知识需求分析，提炼 K-01~K-05
  演示四-1B → 形态决策矩阵（rule-concept / code-map + 检索引擎）
  演示四-1C → 实创五张卡片 + INDEX.md
  [PPT] §1.5 知识维护：Ingest / Query / Drift 检测

模块二：八节点 Story 开发（41min 演示 + 14min PPT）
  [PPT] §2.0 八节点全景图
  演示四-2A → 节点一 Spec 对齐（挑刺架构师）
  演示四-2B → 节点二 场景测试设计
  演示四-2C → 节点三 详细设计（细到文件×函数 + 四角色 Review）
  演示四-2D → 节点四 TDD（RED→GREEN→REFACTOR）
  演示四-2E → AI CI Pipeline 展示
  演示四-2F → 节点五–七 Code Review + 安全扫描
  演示四-2G → 节点八 准出报告

模块三：复盘五步法（15min 演示 + 7min PPT）
  [PPT] §3.0 复盘为什么比总结难
  演示四-3A → Step 1-2 素材收集 + 挖闪光点/Bad Case
  演示四-3B → Step 3-4 Harness 沉淀 + 减法筛选
  [PPT] §3.5-3.6 Step 5 飞轮图 + 组织复盘节奏

模块四：私有化部署（PPT，15min）
  [PPT] §4 全节
```

---

### 各演示间串联要点

| 衔接点 | 前→后 | 讲师串场词 |
|--------|-------|----------|
| 需求分析→形态决策 | 四-1A→四-1B | "知道需要什么知识了——下一步是决定它以什么形式存在" |
| 形态决策→实创卡片 | 四-1B→四-1C | "形态定了，现在让 AI 把这些知识真正写出来" |
| 知识建设→Spec | 四-1C→四-2A | "知识卡片创建完毕。K-03 就是现在 Spec 对齐的防护网" |
| Spec→测试设计 | 四-2A→四-2B | "Spec 确认了——测试用例不是等代码写完再想，现在就设计" |
| 测试设计→详细设计 | 四-2B→四-2C | "场景全了——详细设计不是凭感觉写，是把场景映射到文件和函数" |
| 详细设计→TDD | 四-2C→四-2D | "设计确认了。TDD 起步——先写测试，让 AI 看到失败" |
| TDD→CI Pipeline | 四-2D→四-2E | "本地 GREEN 了——CI 是让团队每次 push 都得到同等保证" |
| CI→CR/安全 | 四-2E→四-2F | "CI 质量门过了——人工 Review 和安全扫描是 CI 没法替代的" |
| CR/安全→准出报告 | 四-2F→四-2G | "审查完毕——准出报告是把所有证据整合成知情放行的凭据" |
| 准出→复盘 | 四-2G→四-3A | "Story 交付了。复盘不是写总结——是提炼下一次起点" |
| 素材→沉淀 | 四-3A→四-3B | "Bad Case 找到了——现在把它写进 Harness，让 AI 下次不再犯" |

---

### 演示四-1A：知识需求分析 —— 提炼 K-01~K-05（6min）

> **模块**：知识建设 · 需求识别
> **目标**：用业务场景提炼五个知识需求，展示"知识建设即防护网"而非 Wiki

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
git checkout lession_4
# 确认 knowledge/ 目录不存在（或已清空）
ls knowledge/ 2>/dev/null || echo "目录不存在，正常"
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| 参考副本 | `knowledge/cell_gain/K-01.md ~ K-05.md` | 课前已预置，演示时不展示 |
| `gain_control.h` | `srsenb/src/enb/gain_control.h` | PHY 层接口教学 stub |
| `cell_gain.h` | `demo/cell_gain/cell_gain.h` | 错误码 + MockPhyLayer 定义 |

#### 演示步骤

**Step 1：设定业务场景（~1min）**

在 Claude Code 中粘贴：

```
背景：LTE 工业专网，一个工厂有 30 个工业设备连接到 srsRAN_4G 基站。
RF 工程师每周 1-2 次需要通过运控系统远程下发小区增益参数（cell_gain）。
参数 gain_db 控制发射功率，范围 [-20, +20] dB，
只有在授权白名单内的小区 ID（cell_id）才允许被操作。

我需要为 cell_gain 这个功能做 AI 编码之前的知识建设。
请帮我分析：AI 在开发这个功能时，最容易犯哪些错误？
把这些问题整理成 5 个知识需求（K-01~K-05），
每个知识需求包含：
1. 知识内容（一句话说明需要固化什么知识）
2. 知识类型：rule-concept-card（约束/概念）或 code-map-card（代码位置/接口）
3. 检索引擎：llm-wiki（随 CLAUDE.md 加载）/ es-fulltext / vector-store
4. 必要性说明（AI 若没有此知识会犯什么错）

不要提方案，不要写代码。先给出分析。
```

**讲师口述**："注意 prompt——我没有说'给我写 wiki'。我说的是'AI 最容易犯哪些错误'。知识建设的起点是 AI 的盲点，不是我们自己觉得重要的东西。"

**预期 AI 输出**：五条结构化分析，包含 K-01（业务背景和约束）、K-02（代码地图）、K-03（在线生效约束和调用顺序）、K-04（历史风险，如 atoi() 越界）、K-05（测试基线）。

**Step 2：确认 K-03 是核心（~1min）**

若 AI 输出包含 K-03（调用顺序约束），展示并强调：

**讲师口述**："看 K-03——白名单检查和 PHY 调用之间有严格顺序约束：先范围检查，再白名单，最后才是 PHY 调用。没有这条知识，AI 极可能把 PHY 调用写在白名单检查之前。不是因为 AI 笨，是因为它没有这个领域约束。"

若 AI 没有提出 K-03，追问：

```
白名单检查和 PHY 调用之间，有什么时序约束需要固化为知识？
如果顺序错了会有什么后果？
```

**Step 3：确认输出结构（~1min）**

快速确认五条输出的结构是否包含四个字段，若有缺失：

```
K-03 缺少"必要性说明"，请补充：如果 AI 没有这条知识，具体会写出什么错误代码？
```

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | PPT 过渡 / 宣布开始演示 | "以终为始——先建知识，再开发" |
| 0:30 | 粘贴 Step 1 prompt | "注意：问 AI 的盲点，不是问自己觉得重要的" |
| 1:00 | Claude 分析输出中 | 口述："它在列举 AI 最容易犯的错" |
| 2:30 | 输出完成，展示五条 | 找 K-03，着重展示 |
| 3:30 | 讲解 K-03 必要性 | "调用顺序错了——PHY 在白名单检查前被调用" |
| 4:30 | 追问 / 补充缺失字段 | 按需执行 |
| 5:30 | 金句总结 | "知识建设不是写 Wiki，是把 AI 最容易犯错的地方写成防护网。" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| AI 没有提出 K-03 | 中 | 使用准备好的追问话术引导 |
| 输出超过 5 条 | 低 | "AI 给了更多——我们做减法，核心是这 5 条" |
| 执行超 6min | 低 | Step 3 补字段可跳过，口述说明四字段结构 |

#### 演示后恢复

```bash
# 知识目录由 AI 创建（或未创建），演示四-1C 会正式创建
# 本演示无文件修改，无需恢复
```

---

### 演示四-1B：形态选择 —— 四种 OKF 形态映射 + 检索引擎决策（4min）

> **模块**：知识建设 · 形态决策
> **目标**：对 K-01~K-05 逐一决策知识卡片形态和检索引擎，展示决策矩阵

#### 前置准备

```bash
# 本演示接续四-1A，无需额外准备
# 确认 K-01~K-05 分析结果已在当前 Claude 会话中
```

#### 演示步骤

**Step 1：形态决策 prompt（~2min）**

在 Claude Code 中粘贴：

```
基于刚才分析的 K-01~K-05，为每条知识需求做形态决策：
1. 知识卡片类型：rule-concept-card（规则/约束/概念）还是 code-map-card（代码位置/接口映射）？
2. 检索引擎：
   - llm-wiki：随 CLAUDE.md 加载，每次对话都注入，适合高频约束
   - es-fulltext：按关键词精确搜索，适合接口/文件名查找
   - vector-store：语义相似搜索，适合历史案例/Bad Case

输出格式：表格（K-ID / 知识摘要 / 卡片类型 / 检索引擎 / 理由一句话）
```

**预期输出**（展示给学员）：

| K-ID | 知识摘要 | 卡片类型 | 检索引擎 | 理由 |
|------|---------|---------|---------|------|
| K-01 | 业务背景和操作频率 | rule-concept-card | llm-wiki | 高频背景，每次对话都需要 |
| K-02 | gain_control.h 代码位置 | code-map-card | es-fulltext | 按文件名/函数名精确查找 |
| K-03 | 调用顺序约束（fail-fast） | rule-concept-card | llm-wiki | 高频约束，最关键防护网 |
| K-04 | atoi() 越界历史风险 | rule-concept-card | vector-store | 历史 Bad Case，语义相似搜索 |
| K-05 | 六类测试场景基线 | code-map-card | es-fulltext | 测试用例按场景名检索 |

**Step 2：展示 + 口述决策逻辑（~1.5min）**

**讲师口述**：
- "K-01 和 K-03 选 llm-wiki——每次 AI 对话都自动注入，AI 永远带着这两条约束工作。"
- "K-04 选 vector-store——这是历史 Bad Case，下次遇到语义相似的问题，相似搜索自动关联过来。"
- "K-02、K-05 选 es-fulltext——代码位置和测试场景按名字精确找，不需要语义。"
- "形态不是拍脑袋——三个维度：知识类型 / 使用频率 / 检索方式。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | 口述：形态决策是什么 | "卡片类型 + 检索引擎——两个维度" |
| 0:30 | 粘贴 Step 1 prompt | "让 AI 把刚才的分析转换成决策矩阵" |
| 1:30 | 展示输出表格 | 对照预期表格，找差异点 |
| 2:30 | 口述 llm-wiki vs vector-store 对比 | "高频约束 vs 历史案例——不同的访问模式" |
| 3:30 | 金句 | "三个维度：知识类型 / 使用频率 / 检索方式。不是拍脑袋。" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| AI 检索引擎选择和预期不同 | 中 | 直接展示预期决策矩阵，讲解判断依据 |
| 时间不足 | 低 | 直接展示 PPT 中的决策矩阵图，口述解释 |

#### 演示后恢复

```bash
# 纯只读 + 对话，无文件修改，无需恢复
```

---

### 演示四-1C：实创知识卡片 + 索引页（8min）

> **模块**：知识建设 · 卡片创建
> **目标**：AI 实创五张卡片和 INDEX.md，重点展示 K-03 Anti-pattern 结构和 K-04 历史风险

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
# 确认 knowledge/ 目录不存在（P0 步骤已清空）
ls knowledge/ 2>/dev/null && echo "需要先清空" || echo "目录不存在，正常"
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| K-01~K-05 参考副本 | `knowledge/cell_gain/K-01.md ~ K-05.md` | 课前备用（P0 已清空，此为 git 跟踪文件） |
| `INDEX.md` 参考副本 | `knowledge/cell_gain/INDEX.md` | 课前备用 |
| `cell_gain.h` | `demo/cell_gain/cell_gain.h` | 错误码定义（K-03 内容依据） |

#### 演示步骤

**Step 1：创建卡片 prompt（~4min）**

在 Claude Code 中粘贴：

```
根据以下知识需求清单，创建 cell_gain 知识包：

1. 在 knowledge/cell_gain/ 目录下创建 K-01~K-05 五张卡片
2. 每张卡片使用以下格式：
   ---
   type: [rule-concept-card / code-map-card]
   id: [K-0X]
   story: cell_gain
   retrieval: [llm-wiki / es-fulltext / vector-store]
   ---
   # [标题]
   [内容]

3. K-03 必须包含：
   - 校验顺序（范围检查→白名单→PHY→审计）
   - 正例代码（fail-fast 写法）
   - 反例（3 个 Anti-pattern，说明会导致什么问题）

4. K-05 必须固化六类测试场景名称：
   正常路径 / 范围越界（上）/ 范围越界（下）/ 白名单拒绝 / PHY失败 / 审计完整性

5. 最后创建 INDEX.md：
   - 按开发节点分组（Spec对齐 / 测试设计 / 详细设计 / TDD）
   - 检索映射表（K-ID / 卡片类型 / 检索引擎 / 一句摘要）

在创建文件前先运行：mkdir -p knowledge/cell_gain
```

**讲师口述**："注意 K-03 的三个 Anti-pattern——这是这张卡片的核心价值。AI 下次开发时，会在 Spec 阶段就读到这三个反例，不用等到 Review 才发现。"

**Step 2：展示 K-03（~2min）**

生成完成后，重点展示 `knowledge/cell_gain/K-03.md`：

```bash
cat knowledge/cell_gain/K-03.md
```

关注三个 Anti-pattern：
- Anti-pattern 1：PHY 调用在白名单检查之前（最常见——没有先检查资格就执行）
- Anti-pattern 2：范围检查在白名单检查之后（I/O 浪费——白名单失败仍做了文件 I/O）
- Anti-pattern 3：审计在 PHY 调用之前（审计记录成功但 PHY 可能随后失败，数据不一致）

**讲师口述**："K-04——atoi() 越界。这是工程实践中真实踩过的坑：atoi('99999') 在某些平台静默截断。AI 如果不知道这条历史，下次写字符串转 gain_db 的代码，还是会用 atoi()。"

**Step 3：展示 INDEX.md（~1min）**

```bash
cat knowledge/cell_gain/INDEX.md
```

**讲师口述**："INDEX 的作用是让 AI 在对话开始时，通过 CLAUDE.md → INDEX.md 这条链路，知道该去查哪张卡片。不索引就不存在。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | 粘贴 Step 1 prompt | "五张卡 + 一张索引——AI 现在是知识建设者" |
| 0:15 | 观察 mkdir 执行 | "先建目录——AI 知道在操作前检查" |
| 2:00 | K-01~K-05 创建中 | 口述各卡片的用途 |
| 4:00 | 输出完成，展示 K-03 | "三个 Anti-pattern——这才是防护网" |
| 5:30 | 重点展示 K-04 | "历史踩坑：atoi() 越界" |
| 6:30 | 展示 INDEX.md | "不索引就不存在" |
| 7:30 | 金句总结 | "知识包创建完毕。接下来每个开发节点都会引用这些卡片。" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| K-03 Anti-pattern 未生成 3 条 | 中 | 追问："请给出三个具体的调用顺序错误写法作为 Anti-pattern" |
| 创建文件失败（权限/路径） | 低 | 展示参考副本文件（git checkout knowledge/cell_gain/） |
| 执行超 8min | 中 | Step 2/3 跳过 cat，直接展示参考副本 |

#### 演示后恢复

```bash
# knowledge/ 目录在演示中创建，后续演示仍需使用
# 演示结束后的全局恢复会清理
# 本演示内无需中途恢复
```

---

### 演示四-2A：节点一 Spec 对齐 —— AI 扮演"挑刺架构师"（6min）

> **模块**：八节点 Story · 节点一
> **目标**：展示带/不带知识卡片的 Spec 质量对比，强调知识驱动的需求对齐

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
# 确认 knowledge/cell_gain/ 已创建（四-1C 产物）
ls knowledge/cell_gain/K-01.md knowledge/cell_gain/K-03.md
# 确认 docs/cell_gain/spec.md 存在（预置参考）
ls docs/cell_gain/spec.md
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `K-01.md` | `knowledge/cell_gain/K-01.md` | 业务背景约束 |
| `K-03.md` | `knowledge/cell_gain/K-03.md` | 调用顺序约束（核心防护网） |
| `spec.md` | `docs/cell_gain/spec.md` | 演示二G 证据（预置参考实现） |

#### 演示步骤

**Step 1：不带知识卡片的 Spec（PPT 展示，~1.5min）**

展示 PPT 预制截图：无 K-01/K-03 注入时，AI 生成的 Spec 中"待确认项"只有通用问题（超时时间、并发限制等），缺少：
- 调用顺序约束（PHY 和白名单的顺序）
- 在线生效语义（改参数后 PHY 立即生效还是下次调度？）
- 白名单格式和加载时机

**讲师口述**："这个 Spec 看起来很专业，但对 cell_gain 来说是空洞的。没有知识卡片，AI 不知道自己不知道什么。"

**Step 2：带知识卡片的 Spec（live demo，~3min）**

在 Claude Code 中粘贴：

```
你是一位经验丰富的嵌入式基站系统架构师，态度严苛，专门找漏洞。
背景知识（优先参考）：
@knowledge/cell_gain/K-01.md
@knowledge/cell_gain/K-03.md

任务：为运控侧远程下发 cell_gain 参数功能起草 Spec。

要求：
1. 先不要设计，不要写代码
2. 用六块结构起草：背景与目标 / 本次范围 / 非范围 / 风险与约束 / 验收条件 / 待确认项
3. "待确认项"按优先级排序，最高优先级必须是"可能导致需求作废"的问题
4. 扮演"挑刺架构师"——主动找出 PM/业务方没提到、但必须明确的约束

在我回答之前，不要给出任何实现方案。
```

**Step 3：展示差异（~1.5min）**

对比两个 Spec 的"待确认项"：

**讲师口述**：
- "有了 K-03——你看，AI 的第一条待确认项是'PHY 调用失败时，白名单是否需要回滚？'这是真正的系统级问题。"
- "K-01 给了业务背景——AI 问出了'RF 工程师下发参数后多久生效？'这直接决定实现方案是同步还是异步。"
- "不是 AI 更聪明了——是知识卡片让 AI 知道该往哪里挑刺。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | PPT 展示无知识卡片的 Spec 截图 | "看待确认项——全是通用问题" |
| 1:30 | 粘贴 Step 2 prompt | "@引用知识卡片——AI 带着防护网问问题" |
| 2:00 | Claude 生成 Spec | 观察六块结构 |
| 3:30 | 定位"待确认项"，展示第一条 | "PHY 失败回滚——这才是 domain 问题" |
| 4:30 | 对比两版待确认项 | "有/无知识卡片的差距" |
| 5:30 | 口述总结 | "AI 不是更聪明了——是知道该往哪挑刺" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| AI 没有问出 PHY 失败回滚问题 | 中 | 追问："白名单和 PHY 调用的顺序有什么风险需要在 Spec 中明确？" |
| 六块结构缺失 | 低 | 追问："'非范围'章节很重要，请补充" |
| 执行超 6min | 低 | Step 3 对比展示 PPT 截图即可 |

#### 演示后恢复

```bash
# Spec 输出在对话中，无文件写入，无需恢复
```

---

### 演示四-2B：节点二 场景测试设计 —— 六类场景全覆盖（5min）

> **模块**：八节点 Story · 节点二
> **目标**：基于知识卡片生成六类场景测试集，强调"场景 3（下界）最容易漏"和 call_count 验证技术

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
ls knowledge/cell_gain/K-03.md knowledge/cell_gain/K-05.md
# 确认 cell_gain.h 中的错误码
grep -n "ERR_" demo/cell_gain/cell_gain.h
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `K-03.md` | `knowledge/cell_gain/K-03.md` | 调用顺序约束 |
| `K-05.md` | `knowledge/cell_gain/K-05.md` | 六类测试场景基线 |
| `cell_gain.h` | `demo/cell_gain/cell_gain.h` | 错误码 + MockPhyLayer |
| `test_summary.md` | `docs/cell_gain/test_summary.md` | 演示二G 证据（预置参考） |

#### 演示步骤

**Step 1：场景测试设计 prompt（~3min）**

在 Claude Code 中粘贴：

```
基于已确认的 Spec 和以下知识卡片，为 cell_gain 功能生成完整测试集。
@knowledge/cell_gain/K-03.md
@knowledge/cell_gain/K-05.md

覆盖六类场景（K-05 中的基线）：
1. 正常路径
2. 范围越界（上界：gain_db > 20）
3. 范围越界（下界：gain_db < -20）
4. 白名单拒绝（cell_id 不在白名单）
5. PHY 失败（PHY 层返回 -1）
6. 审计完整性（audit 日志字段完整性）

每类至少 2 个用例，必须包含：
- 用例 ID（如 TC-001）
- 目标
- 前置条件
- 详细步骤
- 预期结果
- 关键校验点

重要约束：
- PHY 层依赖使用 MockPhyLayer（含 call_count 字段），用于验证"白名单拒绝时 PHY 不应被调用"
- 场景 4（白名单拒绝）的校验点必须包含 mock.call_count == 0 的验证
- 场景 3（下界）gain_db 的边界值选取 -20、-21 两个用例
```

**Step 2：展示重点场景（~2min）**

生成完成后，依次展示：

**场景 3（下界）**：

**讲师口述**："下界是最容易漏的。上界 gain_db > 20 大家都记得——下界 gain_db < -20 经常在代码审查前发现不了，因为负数判断和正数判断不对称。这里要求 gain_db = -21 和 -20 各一个用例。"

**场景 4（白名单拒绝）**，找 `call_count == 0` 校验点：

**讲师口述**："call_count == 0——这个校验不是测功能正确性，是测隔离性。白名单拒绝时 PHY 层绝对不应该被调用。没有 mock 的 call_count，你无法验证这条隔离约束。"

**场景 5（PHY 失败）**，找 audit phy_error 校验：

**讲师口述**："PHY 失败后 audit 必须写 phy_error——不然运维人员看日志以为一切正常。audit 完整性场景的核心就是这类'失败也要留痕'。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | 粘贴 prompt | "@引用 K-03/K-05，锚定场景基线" |
| 0:15 | Claude 生成中 | 口述："注意 call_count 的作用" |
| 2:30 | 展示场景 3（下界） | "最容易漏的——下界" |
| 3:30 | 展示场景 4，找 call_count | "验证隔离性，不是功能性" |
| 4:30 | 展示场景 5，找 phy_error | "失败也要留痕" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| 场景 3 只生成上界 | 中 | 追问："场景 3 下界 gain_db = -21 的用例呢？" |
| 场景 4 缺 call_count 校验 | 中 | 追问："白名单拒绝时如何验证 PHY 完全没有被调用？" |
| 输出格式混乱 | 低 | 追问："按 TC-001 格式重新输出场景 4" |

#### 演示后恢复

```bash
# 纯对话输出，无文件写入，无需恢复
```

---

### 演示四-2C：节点三 详细设计 —— 细到文件×函数 + 四角色 Review（6min）

> **模块**：八节点 Story · 节点三
> **目标**：生成"细到文件×函数"的详细设计，再用四角色 AI Review 找出各自最值得修的问题

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
ls knowledge/cell_gain/K-02.md knowledge/cell_gain/K-03.md knowledge/cell_gain/K-04.md
ls demo/cell_gain/cell_gain.h   # 确认接口定义已预置
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `K-02.md` | `knowledge/cell_gain/K-02.md` | 代码地图（文件位置） |
| `K-03.md` | `knowledge/cell_gain/K-03.md` | 调用顺序约束 |
| `K-04.md` | `knowledge/cell_gain/K-04.md` | atoi() 历史风险 |
| `cell_gain.h` | `demo/cell_gain/cell_gain.h` | 接口定义 |

#### 演示步骤

**Step 1：详细设计 prompt（~3min）**

在 Claude Code 中粘贴：

```
基于已确认的 Spec 和测试集，以及以下知识卡片，输出 cell_gain 功能的详细设计：
@knowledge/cell_gain/K-02.md
@knowledge/cell_gain/K-03.md
@knowledge/cell_gain/K-04.md

粒度要求：细到"改哪个文件的哪个函数"。

覆盖六个设计决策：
1. 控制面入口：cmd_cell_gain 函数签名（参数类型、返回值、头文件归属）
2. 白名单数据结构：内存布局、加载时机（启动 vs 每次调用）、SIGHUP 热更新语义
3. 校验层顺序：为什么范围检查在前（fail-fast）、白名单在后（减少文件 I/O）
4. 在线生效边界：参数下发后 PHY 立即切换（教学简化语义）
5. 回滚方案：PHY 失败时重新下发旧值 + 写 audit phy_error
6. 审计日志字段：timestamp/cell_id/gain_db/result/operator 五个字段及格式

最后给出受影响文件清单（文件路径 / 改动类型 / 改动原因）。
```

**Step 2：四角色 Review prompt（~2.5min）**

设计输出完成后，立即粘贴：

```
请用四个角色分别 Review 刚才的详细设计，每个角色只找最值得修的 1 个问题：

角色 1 - 业务正确性审查员：聚焦"业务逻辑是否和 Spec 对齐"
角色 2 - 运行时安全审查员：聚焦"内存安全、整数溢出、空指针"（参考 K-04 历史风险）
角色 3 - 异常回滚审查员：聚焦"每个失败路径是否有对应的回滚和审计"
角色 4 - 可维护性审查员：聚焦"函数职责是否单一、命名是否清晰"

输出格式：
角色 X：[问题描述] → [建议修改方向]
```

**讲师口述**：看到角色 2 的输出后重点展示：

**讲师口述**："看角色 2——运行时安全。它找到了 atoi() 的风险。K-04 里记录的历史 Bad Case，AI Review 又一次独立发现了。这说明什么？历史踩过的坑，写进知识库，下次 AI 主动预警——不需要等到代码合并才发现。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | 粘贴 Step 1 prompt | "粒度：细到文件×函数" |
| 0:15 | Claude 生成设计 | 观察六个决策点 |
| 2:30 | 展示受影响文件清单 | "改哪个文件，为什么改" |
| 3:00 | 粘贴 Step 2 四角色 prompt | "现在让 AI 自己 Review 自己" |
| 4:00 | 展示四角色输出 | 重点找角色 2 的 atoi() 警告 |
| 5:00 | 讲解角色 2 发现 K-04 风险 | "历史教训被独立发现——知识库的价值" |
| 5:30 | 总结 | "四角色 Review 不替代人工，但能在 5 分钟内给出四个维度的初筛" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| 角色 2 没找到 atoi() | 中 | 追问："K-04 里提到的 atoi() 风险在当前设计中有体现吗？" |
| 设计过于简略缺少六决策点 | 低 | 追问："校验层顺序的详细设计在哪里？" |
| 执行超 6min | 中 | Step 2 只展示角色 1 和角色 2 的输出 |

#### 演示后恢复

```bash
# 纯对话输出，无文件写入，无需恢复
```

---

### 演示四-2D：节点四 TDD —— RED→GREEN→REFACTOR（12min）

> **模块**：八节点 Story · 节点四
> **目标**：展示 C++ TDD 完整三阶段，特别强调 RED = 链接错误（不是运行时失败）

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
# 确认演示文件已清空（P0 步骤执行后）
wc -l demo/cell_gain/cell_gain.cc    # 预期：0 或空
wc -l demo/cell_gain/test_cell_gain.cc  # 预期：0 或空

# 确认 CMakeLists 和 cell_gain.h 存在
ls demo/cell_gain/CMakeLists.txt
ls demo/cell_gain/cell_gain.h

# 验证 cmake 子项目可配置
cd demo/cell_gain && cmake -S . -B build 2>&1 | tail -3
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `CMakeLists.txt` | `demo/cell_gain/CMakeLists.txt` | 独立 CMake 子项目 |
| `cell_gain.h` | `demo/cell_gain/cell_gain.h` | 接口定义（演示前只读） |
| `cell_gain.cc` | `demo/cell_gain/cell_gain.cc` | RED 阶段为空，GREEN 由 AI 填写 |
| `test_cell_gain.cc` | `demo/cell_gain/test_cell_gain.cc` | RED 阶段由 AI 生成 |
| 参考实现 | `demo/cell_gain/cell_gain.cc.ref` | 应急备用 |
| 参考测试 | `demo/cell_gain/test_cell_gain.cc.ref` | 应急备用 |

#### 演示步骤

---

##### Phase 1：RED（3min）

**Step 1：先展示 cell_gain.h 接口定义（~30s）**

```bash
cat demo/cell_gain/cell_gain.h
```

**讲师口述**："这是已经预置的接口文件——`PhyLayer` 抽象基类、`MockPhyLayer`（含 `call_count`）、错误码定义。这就是 TDD 的起点：接口定义好，实现为空。"

**Step 2：写测试代码 prompt（~2min）**

在 Claude Code 中粘贴：

```
Phase 1 - RED：请为 cell_gain 功能编写测试代码，保存到 demo/cell_gain/test_cell_gain.cc。

约束：只写测试代码，不写实现代码。
使用 gtest，MockPhyLayer 定义在 cell_gain.h 中（含 call_count 字段）。

测试覆盖 4 条路径：

1. 正常路径
   - 白名单内的 cell_id（如 cell_id=1），合法 gain_db（如 10）
   - 预期：返回 0，audit 日志写 success，mock.call_count == 1

2. 白名单拒绝
   - cell_id 不在白名单（如 cell_id=99）
   - 预期：返回 ERR_NOT_IN_WHITELIST，mock.call_count == 0，audit 写 denied

3. PHY 失败
   - mock.mock_return_value = -1（PHY 层模拟失败）
   - 预期：返回 ERR_PHY_FAILURE，audit 写 phy_error

4. 范围超限
   - gain_db = 25（超出上限 20）
   - 预期：返回 ERR_PARAM_OUT_OF_RANGE，mock.call_count == 0（PHY 不被调用）
```

**Step 3：触发 RED（链接错误）（~30s）**

```bash
cd demo/cell_gain && cmake -S . -B build && cmake --build build 2>&1 | tail -10
```

**预期输出**（RED 状态）：

```
/usr/bin/ld: undefined reference to `cmd_cell_gain(unsigned int, int, PhyLayer*, char const*, char const*)'
collect2: error: ld returned 1 exit status
```

**讲师口述**：
- "看——`undefined reference`。这是链接错误，不是测试失败。"
- "C++ TDD 的 RED 和 Python 不一样——Python 的 RED 是运行 pytest 然后看 FAILED。C++ 的 RED 是编译能过，但链接过不了，因为函数体根本不存在。"
- "这是正确的 RED 状态。测试写好了——函数签名对了，但 cell_gain.cc 是空的，链接找不到实现。"

---

##### Phase 2：GREEN（5min）

**Step 4：写最少实现 prompt（~3min）**

在 Claude Code 中粘贴：

```
Phase 2 - GREEN：在 demo/cell_gain/cell_gain.cc 中编写 cmd_cell_gain() 的最少实现，
使 Phase 1 的 4 个测试用例全部通过。

函数签名：
int cmd_cell_gain(uint32_t cell_id, int32_t gain_db, PhyLayer* phy,
                  const char* whitelist_path, const char* audit_log_path);

规则：
1. 不允许修改测试代码的任何验收语义
2. 如果你认为测试有问题，先告诉我，不要自作主张修改测试
3. 实现要足够让测试通过，但不需要完美——先 GREEN 再 REFACTOR

调用顺序必须严格遵守（参考 K-03）：
范围检查 → 白名单加载 → PHY 调用 → 审计写入
```

**Step 5a：验证测试文件未被修改（~30s）**

```bash
git diff demo/cell_gain/test_cell_gain.cc
```

**预期**：无输出（空 diff）。

**讲师口述**："TDD 铁律——GREEN 阶段只能改实现，不能改测试。如果 AI 改了测试文件，这里会有 diff。现在是空 diff，好。"

**Step 5b：编译并运行测试（~1min）**

```bash
cd demo/cell_gain && cmake --build build && ./build/test_cell_gain
```

**预期输出**（GREEN 状态）：

```
[==========] Running 4 tests from 1 test suite.
[----------] 4 tests from CellGainTest
[ RUN      ] CellGainTest.NormalPath
[       OK ] CellGainTest.NormalPath (0 ms)
[ RUN      ] CellGainTest.WhitelistReject
[       OK ] CellGainTest.WhitelistReject (0 ms)
[ RUN      ] CellGainTest.PhyFailure
[       OK ] CellGainTest.PhyFailure (0 ms)
[ RUN      ] CellGainTest.OutOfRange
[       OK ] CellGainTest.OutOfRange (0 ms)
[----------] 4 tests passed (0 ms total)
[==========] 4 tests ran. (0 ms total)
[  PASSED  ] 4 tests.
```

**讲师口述**："GREEN 了。注意：我们的目标不是'最漂亮的实现'，是'最快通过测试'。下面 REFACTOR。"

---

##### Phase 3：REFACTOR（4min）

**Step 6：重构 prompt（~2min）**

在 Claude Code 中粘贴：

```
Phase 3 - REFACTOR：对 cell_gain.cc 进行重构，提高可读性和可维护性。
在重构过程中，每次修改后立即运行测试确认仍然 GREEN。

重构方向：
1. 提取 is_cell_in_whitelist(cell_id, whitelist_path) 独立函数
2. 提取 write_audit_log(audit_log_path, cell_id, gain_db, result) 独立函数
3. 消除魔法数字：GAIN_DB_MIN (-20) 和 GAIN_DB_MAX (20) 用具名常量
4. 为 audit 日志字段格式添加注释（timestamp 格式、result 枚举值）

每抽取一个函数后运行：
cd demo/cell_gain && cmake --build build && ./build/test_cell_gain
```

**Step 7：至少运行两次测试命令，演示节奏**

观察 AI 是否在每次修改后主动运行测试。若没有，讲师主动运行并口述：

```bash
cd demo/cell_gain && cmake --build build && ./build/test_cell_gain 2>&1 | tail -3
```

**讲师口述**（每次 PASSED 后说）：
- "PASSED——小步重构，立即验证。不是等全部改完再跑测试。"
- "REFACTOR 结束——测试还是绿的，说明我们只是改了内部结构，没有改行为。"

**Step 8：最终验证（~30s）**

```bash
cd demo/cell_gain && cmake --build build && ./build/test_cell_gain
```

**讲师口述**：
- "RED → GREEN → REFACTOR——三阶段完成。"
- "这个节奏不是紫光展锐独有的，这是整个行业的 TDD 节奏。AI 加速了每个阶段，但节奏没变。"

---

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | 展示 cell_gain.h | "接口已定义——TDD 的起点" |
| 0:30 | 粘贴 Phase 1 prompt | "只写测试，不写实现" |
| 2:00 | 测试文件生成完成 | 确认四个测试用例存在 |
| 2:30 | 执行编译命令 | "看 undefined reference——这就是 RED" |
| 3:00 | 粘贴 Phase 2 prompt | "最少实现——先通过再说" |
| 5:00 | 验证 test_cell_gain.cc diff | "空 diff——AI 没改测试" |
| 5:30 | 运行测试 | "4 PASSED——GREEN" |
| 6:00 | 粘贴 Phase 3 prompt | "现在重构——行为不变，结构改善" |
| 8:00 | 第一次小步重构完成 | 立即运行测试，确认绿 |
| 10:00 | 第二次小步重构完成 | 再次运行测试 |
| 11:30 | 最终验证 | "RED→GREEN→REFACTOR 完成" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| RED 阶段出现语法错误而非链接错误 | 中 | 讲解："AI 写的函数声明和 cell_gain.h 不一致——这也是 RED，但类型不同" |
| GREEN 阶段 AI 修改了测试文件 | 低 | 展示 git diff，说明："TDD 红线——还原测试文件，重新生成实现" |
| 4 个测试未全部 PASS | 中 | 追问 AI："第 N 个测试失败，错误是 X，请分析并修复实现，不要改测试" |
| REFACTOR 后测试变红 | 低 | 展示"这正是有测试的价值——重构失误立即被抓住" |
| 网络慢导致超时 | 低 | 切换到参考实现：`cp demo/cell_gain/cell_gain.cc.ref demo/cell_gain/cell_gain.cc` |

#### 演示后恢复

```bash
# 本演示写入了两个文件，保留用于后续演示四-2E/2F/2G
# 如需重新演示，恢复空文件：
> demo/cell_gain/cell_gain.cc
> demo/cell_gain/test_cell_gain.cc
rm -rf demo/cell_gain/build/
```

---

### 演示四-2E：AI CI Pipeline 展示 —— 四并行质量门（4min）

> **模块**：八节点 Story · AI CI/CD
> **目标**：展示 `.github/workflows/ai-ci.yml` 四并行 Job，结合预制 CI 报告理解 AI 嵌入流水线的价值

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
ls .github/workflows/ai-ci.yml
ls docs/cell_gain/ci_report.md
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `ai-ci.yml` | `.github/workflows/ai-ci.yml` | 四并行 Job 定义 |
| `ci_report.md` | `docs/cell_gain/ci_report.md` | 预制 CI 综合报告示例（演示二G 也会用） |

#### 演示步骤

**Step 1：展示 ai-ci.yml 结构（~2min）**

```bash
cat .github/workflows/ai-ci.yml
```

展示四个并行 Job：

| Job | 名称 | 工具 | 质量门 |
|-----|------|------|--------|
| `ai-code-review` | AI Code Review | Claude Haiku（速度优先） | 发现 CRITICAL → fail |
| `security-scan` | 安全扫描 | AI 安全 Agent | 发现 CWE-HIGH → fail |
| `unit-test` | 单元测试 | gtest | 任意 FAILED → fail |
| `coverage-gate` | 覆盖率门控 | gcov/lcov | 覆盖率 < 70% → fail |

**讲师口述**：
- "四个 Job 并行——不是串行等待。Code Review、安全扫描、测试、覆盖率同时跑。"
- "AI Code Review Job 用 Haiku——不需要最强模型，需要最快。每次 push 都要跑，Haiku 3x 更便宜、2x 更快。"
- "覆盖率门控 70%——这是 srsRAN 4G 的 cell_gain 教学代码阈值。生产环境你们可以调到 85%。"

**Step 2：展示 ci_report.md 预制报告（~1.5min）**

```bash
cat docs/cell_gain/ci_report.md
```

**讲师口述**：
- "这是一个预制的 CI 综合报告示例——Code Review 的发现、安全扫描的告警、测试结果、覆盖率数字，四个 Job 的结果整合在一份报告里。"
- "注意覆盖率数字——会在演示二G 的准出报告里引用这个真实数据。"
- "私有化部署场景下，AI CI 调用内网模型，代码 diff 不出公网。这是紫光展锐实际部署时的关键诉求——代码不能离内网。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | 口述 CI 在八节点中的位置 | "节点四 TDD GREEN 了，下一步是 CI 门" |
| 0:30 | cat ai-ci.yml | "四个 Job 并行" |
| 1:30 | 展示 Job 表格 | "速度优先用 Haiku，覆盖率门 70%" |
| 2:30 | cat ci_report.md | "四 Job 结果整合报告" |
| 3:00 | 私有化部署口述 | "代码 diff 不出内网——关键约束" |
| 3:30 | 总结 | "AI 嵌入 CI，不是替代 CI" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| ai-ci.yml 不存在 | 低 | 展示 PPT 截图中的 YAML 片段 |
| ci_report.md 格式混乱 | 低 | 口述报告四段结构 |

#### 演示后恢复

```bash
# 纯只读，无文件修改，无需恢复
```

---

### 演示四-2F：节点五–七 Code Review + 安全扫描（5min）

> **模块**：八节点 Story · 节点五–七
> **目标**：五角色 Code Review + 安全四风险点，重点展示角色 2 发现的 atoi() 复现 K-04

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
# 确认 TDD 产物存在（四-2D 产物）
ls demo/cell_gain/cell_gain.cc && wc -l demo/cell_gain/cell_gain.cc
# 预期：≥30 行（GREEN 实现已生成）
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `cell_gain.cc` | `demo/cell_gain/cell_gain.cc` | TDD 产物（Review 对象） |
| `K-04.md` | `knowledge/cell_gain/K-04.md` | atoi() 历史风险 |

#### 演示步骤

**Step 1：五角色 Code Review prompt（~3min）**

在 Claude Code 中粘贴：

```
对 demo/cell_gain/cell_gain.cc 做五角色 Code Review。
每个角色只找最值得修的 3 个问题，按优先级排序。

角色 1 - 架构正确性：函数职责单一、接口一致性、分层边界
角色 2 - 运行时安全：内存安全、整数溢出、字符串处理（参考 K-04 的历史 Anti-pattern）
角色 3 - 异常路径：每个失败分支是否都有正确的错误码返回和审计写入
角色 4 - 测试可信度：现有测试能否真实覆盖实现，有无只覆盖 happy path 的盲区
角色 5 - 可维护性：命名清晰度、魔法数字、重复逻辑

@knowledge/cell_gain/K-04.md

输出格式：
角色 X（名称）：
  P1: [问题] → [建议]
  P2: [问题] → [建议]
  P3: [问题] → [建议]
```

**Step 2：展示角色 2 发现的 atoi() 风险（~1min）**

Review 完成后，定位角色 2 的输出：

**讲师口述**：
- "看角色 2——运行时安全。它发现了 atoi() 的问题（如果实现中有字符串转换的话）。K-04 写的就是这条历史教训。"
- "K-04 是上次开发时踩的坑，固化成知识库。AI Review 这次独立又找到了它——如果这次代码里还是用 atoi()，它不会放过。"
- "如果这次实现里没有 atoi()，角色 2 就不会报——说明知识库里的规则被正确遵守了。"

**Step 3：展示安全四风险点（~1min）**

继续追问：

```
针对 cmd_cell_gain 的实现，评估以下四类安全风险：
1. 参数注入：whitelist_path 来自外部输入，是否有路径遍历风险
2. 白名单绕过：cell_id 的类型（uint32_t）是否可能被截断绕过白名单
3. 权限越权：是否检查调用方 operator 的权限（当前实现是否留了扩展点）
4. 审计完整性：audit 日志是否可被覆盖/截断
```

**讲师口述**：
- "四个风险点不一定都是 P0 Bug——但都是值得在这个 Story 里明确'我们知道这个风险，我们的决策是 X'。"
- "准出报告会记录这些残余风险——知情放行。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | 粘贴五角色 prompt | "每角色 3 个问题——聚焦，不是大杂烩" |
| 0:15 | Claude Review 中 | 口述角色职责 |
| 2:30 | 展示角色 2 输出 | "atoi() 历史教训——知识库的价值" |
| 3:30 | 粘贴安全四风险 prompt | "安全不只是代码质量——是攻击面" |
| 4:30 | 展示四风险评估 | "知情放行——残余风险在准出报告中记录" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| 角色 2 没有提 atoi() | 中 | "说明实现里正确用了 strtol()——K-04 的规则被遵守了，这是好事" |
| Review 质量不佳 | 低 | 追问："角色 2 请特别检查字符串转整数的代码，参考 K-04" |
| 四-2D 产物不存在 | 低 | 使用参考实现：`cp demo/cell_gain/cell_gain.cc.ref demo/cell_gain/cell_gain.cc` |

#### 演示后恢复

```bash
# 纯只读 + 对话，无文件写入，无需恢复
```

---

### 演示四-2G：节点八 准出报告 —— 证据链生成（3min）

> **模块**：八节点 Story · 节点八
> **目标**：基于三份预制证据文件，生成结论前置的准出报告，展示"知情放行"概念

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
ls docs/cell_gain/spec.md docs/cell_gain/test_summary.md docs/cell_gain/ci_report.md
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `spec.md` | `docs/cell_gain/spec.md` | Spec 草稿（节点一产物） |
| `test_summary.md` | `docs/cell_gain/test_summary.md` | 测试摘要（节点二/四产物） |
| `ci_report.md` | `docs/cell_gain/ci_report.md` | CI 综合报告（节点 CI 产物） |

#### 演示步骤

**Step 1：准出报告 prompt（~2min）**

在 Claude Code 中粘贴：

```
基于 cell_gain Story 的所有产物，生成准出报告。

产物（通过文件引用调入）：
@docs/cell_gain/spec.md
@docs/cell_gain/test_summary.md
@docs/cell_gain/ci_report.md

四段结构：
1. 结论前置：一句话说明"是否可以合并"（YES/NO/CONDITIONAL），理由一句话
2. 改动范围：受影响文件清单 + 改动类型
3. 证据摘要：
   - 测试通过率（引用 test_summary.md 的真实数字）
   - 覆盖率（引用 ci_report.md 的真实数字）
   - Code Review 发现问题数和处理状态
   - 安全扫描结果
4. 残余风险：明确列出已知但当前版本不修复的风险，说明接受理由

格式要求：不超过 2 页，第一行必须是结论。
```

**Step 2：展示生成结果（~1min）**

**讲师口述**：
- "看第一行——结论前置。不是'综合上述分析……'，是'CONDITIONAL: 可以合并，但必须在下个版本前修复 whitelist_path 注入风险'。"
- "第四段残余风险——这不是遮掩问题。恰恰相反，把已知风险明确写出来，说明'我们知道，我们接受，因为 X'。这叫知情放行，不是视而不见。"
- "准出不是代码合并，是知情地放行——知道自己在接受什么。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | 口述准出报告的位置 | "八节点的最后一步——放行凭据" |
| 0:15 | 粘贴 prompt | "@引用三份证据文件" |
| 1:30 | 展示结论前置第一行 | "第一行就是结论，不是摘要" |
| 2:00 | 展示残余风险段 | "知情放行——知道自己在接受什么" |
| 2:45 | 金句 | "准出不是代码合并，是知情地放行。" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| 结论不在第一行 | 中 | 追问："请把结论（YES/NO/CONDITIONAL）放在报告第一行" |
| 证据数字不准确 | 低 | 指出具体文件和行："ci_report.md 第 N 行覆盖率是 X%，请引用真实数字" |

#### 演示后恢复

```bash
# 纯对话输出，无文件写入，无需恢复
```

---

### 演示四-3A：Step 1-2 —— 素材收集 + 挖闪光点/Bad Case（8min）

> **模块**：复盘五步法 · Step 1-2
> **目标**：用 Agent 从 JSONL Session 文件提炼数据，AI 识别三个闪光点和三个 Bad Case

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
# 验证 JSONL 样本可读
jq -r '.type' demo/cell_gain/sample_session.jsonl | sort | uniq -c
# 预期：若干 user / assistant 行

# 预览 JSONL 结构
head -3 demo/cell_gain/sample_session.jsonl | jq .
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `sample_session.jsonl` | `demo/cell_gain/sample_session.jsonl` | 兜底 JSONL 样本（演示素材） |

#### 演示步骤

**Step 1：展示 JSONL Session 文件（~1.5min）**

```bash
SESSION_FILE="demo/cell_gain/sample_session.jsonl"
cat $SESSION_FILE | jq -r '
  if .type == "user" then "USER: " + (.message.content | if type == "array" then .[0].text else . end | .[0:80])
  elif .type == "assistant" then "AI  : " + (.message.content | if type == "array" then .[0].text else . end | .[0:80])
  else empty end
' | head -40
```

**讲师口述**："这是 Claude Code 的 Session 文件——每一轮对话都记录在这里。USER 是我发的 prompt，AI 是 Claude 的回复。复盘的素材就在这个文件里。"

**Step 2：素材收集 prompt（~2min）**

在 Claude Code 中粘贴：

```
我刚完成了 cell_gain Story 的开发。请帮我分析开发过程，收集复盘素材：

分析 demo/cell_gain/sample_session.jsonl，提取以下数据：
1. 总 turn 数（USER 消息数）
2. AI 纠正 turn 数（用户发出"不对"/"重新"/"这里有问题"等纠正信号的 turn）
3. 主要耗时环节（哪类 prompt 产生了最长的 AI 响应？）
4. 知识卡片被引用的次数（@knowledge/cell_gain/ 出现次数）

同时分析 git log：
git log --oneline --since="2 days ago" -- demo/cell_gain/
输出：commit 数量、主要变更类型（feat/fix/refactor 的分布）

注意：如果文件行数超过 2000 行，只分析前 2000 行。
```

**Step 3：挖闪光点和 Bad Case prompt（~3min）**

在 Claude Code 中粘贴：

```
基于刚才的素材数据，以及以下三个预设 Bad Case，进行复盘分析。

预设 Bad Case（开发过程中已知的失误）：
1. Phase 2 GREEN 阶段，AI 第一次尝试修改了 test_cell_gain.cc——违反 TDD 铁律
2. 场景 3（下界 gain_db < -20）在第一版测试用例中遗漏，需要追问才补上
3. 详细设计未给出审计日志字段格式，导致 GREEN 实现中 audit 格式不一致

请分析：
A. 三个闪光点（AI 表现超出预期的地方）
B. 三个 Bad Case 的根因（不是描述现象，是找到"为什么会发生这个失误"）

每个闪光点/Bad Case 格式：
[现象] → [根因分析] → [Harness 层次（CLAUDE.md Rule / SOP Skill / 测试用例）]
```

**讲师口述**（展示 Bad Case 根因）：
- "Bad Case 1 的根因——Phase 2 prompt 没有明确禁止修改测试。AI 认为'最小实现'允许改测试。这是 CLAUDE.md Rule 层的问题：需要固化'GREEN 阶段禁止修改测试文件'。"
- "Bad Case 2 的根因——下界测试比上界更容易遗漏，因为负数越界在心智模型里不如正数直观。K-05 需要明确固化'下界是 -21，不是 -20'。"
- "Bad Case 3 的根因——审计字段格式没有在详细设计中固化。知识卡片 K-03 应该增加 audit format 部分。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | Step 1：展示 JSONL | "Session 文件——复盘素材来源" |
| 1:30 | Step 2：素材收集 prompt | "让 AI 当会计——统计数字" |
| 3:00 | 展示统计结果 | "turn 数 / 纠正 turn / 引用次数" |
| 3:30 | Step 3：挖 Bad Case prompt | "三个预设失误——找根因" |
| 5:00 | 展示 Bad Case 根因 | 重点 Bad Case 1（改测试）和 Bad Case 2（下界） |
| 7:00 | 展示闪光点 | "值得固化到下一个 Story 的起点" |
| 7:30 | 口述 | "复盘不是批评，是提取可沉淀的 Harness 改进点" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| jq 解析 JSONL 失败 | 中 | 直接 `cat sample_session.jsonl | head -50`，口述结构 |
| git log 没有近期 commit | 中 | 跳过 git 分析，用 JSONL 数据代替 |
| Bad Case 根因分析流于表面 | 中 | 追问："根因不是'prompt 不够清晰'，是'缺少什么 Harness 约束'？" |

#### 演示后恢复

```bash
# 纯只读 + 对话，无文件写入，无需恢复
```

---

### 演示四-3B：Step 3-4 —— Harness 沉淀 + 减法筛选（7min）

> **模块**：复盘五步法 · Step 3-4
> **目标**：把 Bad Case 写成具体 Harness 内容，添加到 CLAUDE.md，删掉过期旧规则

#### 前置准备

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
# 确认 CLAUDE.md 存在 ## AI Rules 章节
grep -n "## AI Rules" CLAUDE.md
# 预期：找到行号

# 确认过期规则存在（减法演示需要）
grep -n "所有 cell 操作函数必须返回 void" CLAUDE.md
# 预期：找到该行

# 备份 CLAUDE.md（演示后恢复用）
cp CLAUDE.md CLAUDE.md.bak_demo4
```

#### 关键文件

| 文件 | 路径 | 用途 |
|------|------|------|
| `CLAUDE.md` | `CLAUDE.md` | 演示目标（添加新 Rule，删除过期 Rule） |

#### 演示步骤

**Step 1：定位 ## AI Rules 章节（~30s）**

```bash
grep -n "## AI Rules" CLAUDE.md
```

**讲师口述**："CLAUDE.md 里已经有 ## AI Rules 章节——这是给 AI 的行为约束。每次 Story 复盘，我们往这里加一条新规则，让下一个 Story 的 AI 带着更强的约束工作。"

**Step 2：Harness 沉淀 prompt（~3min）**

在 Claude Code 中粘贴：

```
基于 cell_gain 复盘中发现的两条 Bad Case，生成具体的 Harness 内容：

Bad Case 1：Phase 2 GREEN 阶段，AI 修改了 test_cell_gain.cc
根因：缺少 Rule 约束"GREEN 阶段禁止修改测试文件"

Bad Case 2：场景 3（下界）在测试设计时被遗漏
根因：测试设计 SOP 缺少"明确要求 gain_db 下界用例"的条目

请为每条 Bad Case 生成对应的 Harness 内容：

1. Bad Case 1 → 生成一条 CLAUDE.md Rule，位置：## AI Rules 章节末尾
   格式：- [规则名称]：[一句话约束，可操作，不模糊]

2. Bad Case 2 → 生成 Spec + K-05 更新建议，说明"需要在哪里补充哪一句话"

然后将 Bad Case 1 对应的 Rule 追加到 CLAUDE.md 的 ## AI Rules 章节末尾。
在修改 CLAUDE.md 之前，先展示当前 ## AI Rules 章节的全部内容。
```

**Step 3：展示 Rule 添加结果（~1min）**

```bash
grep -A 20 "## AI Rules" CLAUDE.md
```

**讲师口述**："看——新的 Rule 进去了。从下一个 Story 开始，每次 AI 进入这个项目，它在 CLAUDE.md 里就会读到这条约束。下一次 Phase 2，它就不会再碰测试文件。"

**Step 4：减法筛选 —— 删除过期旧规则（~2min）**

在 Claude Code 中粘贴：

```
CLAUDE.md 的 ## AI Rules 章节里有一条过期规则：
"所有 cell 操作函数必须返回 void..."

请用以下六个问题判断是否应该删除：
1. 这条规则对应的历史问题还存在吗？（接口已变为 int 返回值）
2. 这条规则和当前代码实现是否矛盾？
3. 这条规则有没有被更准确的新规则覆盖？
4. 保留这条规则会不会让 AI 产生错误行为？
5. 上次 Story 有没有因为这条规则触发了问题？
6. 删除这条规则有没有其他风险？

分析完成后，如果六题中有 4 题以上答"应该删除/有风险"，执行删除。
```

**讲师口述**：
- "减法和加法同样重要。规则越堆越多，AI 的 context 越来越重。CLAUDE.md 不是规则博物馆，是活的约束集合。"
- "这条'必须返回 void'——接口早就改了，但规则还在。如果不删，下一个 Story 的 AI 可能因为这条规则给新函数写错返回值。"
- "每做一个 Story，Harness 比上一轮更强——但更强不是更多，是更准。下一个 Story 的起点，比这一个更高。"

#### 时间节奏

| 时刻 | 动作 | 要点 |
|------|------|------|
| 0:00 | grep ## AI Rules | "这是 AI 的行为约束章节" |
| 0:30 | 粘贴 Step 2 prompt | "Bad Case 转 Harness 内容" |
| 2:00 | 展示生成的 Rule 文本 | "可操作，不模糊" |
| 2:30 | grep 验证 Rule 写入 | "Rule 进了 CLAUDE.md" |
| 3:30 | 粘贴 Step 4 减法 prompt | "六个问题判断过期规则" |
| 5:00 | 展示六题分析结果 | "四题以上→删除" |
| 5:30 | 验证删除完成 | "CLAUDE.md 更精简，不是更长" |
| 6:30 | 金句 | "每做一个 Story，Harness 更强；下一个 Story 的起点，比这一个更高。" |

#### 应急预案

| 风险 | 概率 | 应对 |
|------|------|------|
| AI 不执行 CLAUDE.md 写入 | 中 | 追问："请把刚才生成的 Rule 追加到 CLAUDE.md ## AI Rules 章节末尾" |
| 过期规则找不到（grep 无结果） | 低 | 手动检查 CLAUDE.md，找其他明显过期规则 |
| 减法六题分析过于简单 | 中 | 追问："第 4 题——如果 AI 遵守这条规则，下个 Story 会写出什么错误代码？" |

#### 演示后恢复

```bash
mv CLAUDE.md.bak_demo4 CLAUDE.md
```

---

## 演示后全局恢复

> 所有演示完成后，将代码库还原至 `lession_4` 分支的初始状态

```bash
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G

# 1. 恢复 CLAUDE.md（演示四-3B 修改了它）
git checkout -- CLAUDE.md

# 2. 恢复演示文件为空（课前已清空，恢复到空状态）
> demo/cell_gain/cell_gain.cc
> demo/cell_gain/test_cell_gain.cc

# 3. 删除 AI 生成的知识卡片（演示四-1C 创建）
rm -rf knowledge/cell_gain/

# 4. 删除 CMake 构建目录
rm -rf demo/cell_gain/build/

# 5. 删除课前备份文件
rm -f demo/cell_gain/cell_gain.cc.ref
rm -f demo/cell_gain/test_cell_gain.cc.ref
rm -f CLAUDE.md.bak_demo4

# 6. 验证恢复完成
git status
# 预期：
# On branch lession_4
# Changes not staged for commit:
#   modified: demo/cell_gain/cell_gain.cc
#   modified: demo/cell_gain/test_cell_gain.cc
# （两个文件为空，git 能看到空文件的 diff，属正常）

# 7. 最终确认
ls knowledge/ 2>/dev/null && echo "⚠️ knowledge/ 未清理" || echo "✅ knowledge/ 已清理"
ls demo/cell_gain/build/ 2>/dev/null && echo "⚠️ build/ 未清理" || echo "✅ build/ 已清理"
grep "所有 cell 操作函数必须返回 void" CLAUDE.md && echo "✅ CLAUDE.md 已恢复（过期规则在）" || echo "⚠️ CLAUDE.md 可能未恢复"
```

---

## 已有素材清单（第四课）

### 预置文件（`lession_4` 分支）

| 文件 | 路径 | 行数 | 对应演示 |
|------|------|------|---------|
| PHY 接口 stub | `srsenb/src/enb/gain_control.h` | ~30 | 四-2D |
| 独立 CMake | `demo/cell_gain/CMakeLists.txt` | ~20 | 四-2D |
| 接口定义 | `demo/cell_gain/cell_gain.h` | ~50 | 四-2D |
| 参考实现 | `demo/cell_gain/cell_gain.cc` | ~80 | 四-2D（应急） |
| 参考测试 | `demo/cell_gain/test_cell_gain.cc` | ~90 | 四-2D（应急） |
| JSONL 样本 | `demo/cell_gain/sample_session.jsonl` | — | 四-3A |
| Spec 草稿 | `docs/cell_gain/spec.md` | ~40 | 四-2G |
| 测试摘要 | `docs/cell_gain/test_summary.md` | ~30 | 四-2G |
| CI 报告示例 | `docs/cell_gain/ci_report.md` | ~50 | 四-2E / 四-2G |
| AI CI Pipeline | `.github/workflows/ai-ci.yml` | ~60 | 四-2E |
| 知识卡片参考（K-01~K-05） | `knowledge/cell_gain/K-01.md ~ K-05.md` | ~30 各 | 四-1C（应急） |
| 知识索引 | `knowledge/cell_gain/INDEX.md` | ~25 | 四-1C（应急） |
| CLAUDE.md（含 AI Rules） | `CLAUDE.md` | — | 四-3B |

---

*版本：v1（2026-06-22）| 第四课 12 个演示完整步骤*

---

## 第五课：全自动化与组织治理

> **主题**：全自动无人值守流水线 + 组织治理 + L5 治理飞轮
> **演示时长**：待规划
> **正文大纲**：`正文大纲/第五课大纲_v2_2026-05-09.md`

### 演示概览

| 编号 | 演示名称 | 时长 | 说明 |
|------|---------|------|------|
| 5-1 | Headless 模式 CI/CD 集成 | TBD | Claude Code 嵌入 GitLab Pipeline |
| 5-2 | 全自动扫描修复流水线 | TBD | Coverity 扫描 → AI 分流 → 自动修复 → PR |
| 5-3 | 成熟度评估与路线图 | TBD | 从 L2 到 L5 的升级路径 |

> 📝 第五课演示步骤待补充。

---

## 已有素材清单

### 第二课素材（`srsRAN_4G/`）

| 路径 | 用途 | 对应演示 |
|------|------|---------|
| `CLAUDE.md` | 项目级 CLAUDE.md | 2-3 |
| `CLAUDE.local.md` | 本地级 CLAUDE.md（不入 git） | 2-3 |
| `.claude/settings.local.json` | Langfuse 配置 + Hook 配置 | 2-2 / 2-4 |
| `.claude/agents/security-reviewer.md` | 安全审查 Agent | 2-5 |
| `.claude/agents/code-quality-reviewer.md` | 代码质量 Agent | 2-5 |
| `.claude/agents/architecture-reviewer.md` | 架构兼容性 Agent | 2-5 |
| `hooks/stop_check_syntax.py` | Stop Hook 脚本（语法检查） | 2-4 |
| `examples/CLAUDE_企业级示例.md` | 企业级 CLAUDE.md 示例 | 2-3 |
| `examples/CLAUDE_用户级示例.md` | 用户级 CLAUDE.md 示例 | 2-3 |

### 第三课实测产出（`企业培训/001-紫光展锐/第三课_实测/`）

| 文件 | 用途 | 对应演示 |
|------|------|---------|
| `CLAUDE_md_demo.md`（161 行） | CLAUDE.md 实测生成结果 | 三-1 |
| `architecture.svg` / `.png` | 协议栈分层架构图 | 三-2A |
| `api-list.md` | 8 模块 50+ 公共接口 | 三-2A |
| `data-model.md` | 13 模块 30+ struct/enum | 三-2A |
| `CODEMAP.md`（359 行） | Agent 代码地图 | 三-2B |

### 第三课项目内配置（`srsRAN_4G/`）

| 路径 | 用途 | 对应演示 |
|------|------|---------|
| `CLAUDE.md`（109 行） | 项目基础信息 | 三-1 |
| `CODEMAP.md`（430+ 行） | 代码地图（热区/冷区） | 三-2B |
| `docs/project-overview.html`（741 行） | HTML 全景视图 | 三-2A |
| `docs/build-guide.md`（213 行） | 构建指南 | 三-1 |
| `docs/naming-conventions.md`（335 行） | 命名规范 | 三-1 |
| `docs/lsp-setup.md`（210+ 行） | clangd LSP 配置（含交叉编译） | 三-3 |
| `coverity-mcp-server/server.py`（134 行） | MCP Server | 三-4 |
| `coverity-mcp-server/mock_findings.json`（132 行） | 10 条 mock 告警 | 三-4/5 |
| `.claude/settings.local.json`（45 行） | MCP + ToolSearch + Hook 配置 | 三-4/6 |
| `.claude/skills/coverity-triage-sop/SKILL.md` | 分流决策树 Skill | 三-5 |
| `.claude/skills/dev-iterate/SKILL.md` | 编译-测试-修复 Skill | 三-6 |
| `.claude/skills/srsran-security/SKILL.md` | 安全知识库 Skill | 三-7 |
| `.claude/agents/security-reviewer.md` | 安全审查 Agent | 三-7 |
| `.claude/agents/telecom-security-reviewer.md` | 电信协议栈安全 Agent | 三-7 |
| `.claude/agents/embedded-specialist-reviewer.md` | 嵌入式专家 Agent | 三-7 |
| `.claude/agents/compliance-reviewer.md` | 合规审查 Agent | 三-7 |
| `hooks/stop_check_syntax.py` | Stop Hook（语法检查） | 三-6 |
| `tests/test_demo_all.py`（76 测试） | 全部演示验证测试 | — |

---

## 测试验证

```bash
# 运行全部 76 个演示验证测试
cd /root/course/code/ziguangzhanrui_2/srsRAN_4G
python3 -m pytest tests/test_demo_all.py -v

# 预期输出：
# TestDemo1_ClaudeMD           9/9   PASSED ✅
# TestDemo2A_HTMLVisualization  7/7   PASSED ✅
# TestDemo2B_Codemap           6/6   PASSED ✅
# TestDemo3_AST_LSP            6/6   PASSED ✅
# TestDemo4_MCPServer         11/11  PASSED ✅
# TestDemo5_CoveritySkill     11/11  PASSED ✅
# TestDemo6_DevIterate         9/9   PASSED ✅
# TestDemo7_SecurityAgents    17/17  PASSED ✅
# ========================== 76 passed ===========================
```

---

## Review 记录

| 轮次 | 日期 | 内容 |
|------|------|------|
| 第一轮 | 2026-06-08 | 正文对齐、可执行性、教学节奏审查，10 项修复 |
| 第二轮 | 2026-06-08 | 用户反馈修订——演示一重写、演示二拆分、LSP 实际对比等 |
| 四角度 Review | 2026-06-08 | 课程讲师/学员/AI专家/嵌入式专家并行审查 → P0×5 + P1×6 修复 |

- 四角度 Review 汇总：[飞书文档](https://www.feishu.cn/docx/J7O2dpkg8olyajxFuwtcE3qdnxf)
- 迭代结果报告：[飞书文档](https://www.feishu.cn/docx/VC07dn3fCocARAxCRf6cLCcKnYc)

---

## 联系讲师

如果在操作过程中有任何疑问，欢迎添加讲师微信咨询：**xiaohan_chat**

---

*版本：v2（2026-06-09）| 第二课 5 个演示 + 第三课 8 个演示完整步骤 | 76/76 测试通过*
