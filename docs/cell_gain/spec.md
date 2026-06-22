# cell_gain Story — Spec 草稿

> 此文件为演示二G 准出报告的参考证据，由演示二A 产出。

## 背景与目标

LTE 工业专网场景：RF 工程师通过运控台命令行，远程下发指定小区的 cell_gain 参数，实现覆盖优化，无需现场到机房。

## 本次范围（做什么）

实现 `cmd_cell_gain(cell_id, gain_db)` 命令，包含：
- 参数范围校验（[-20, +20] dB）
- 白名单权限控制（/etc/srsran/gain_whitelist.txt）
- PHY 层立即生效（set_cell_gain() 阻塞调用）
- 审计日志记录（/var/log/srsran/audit.log）

## 非范围（明确不做什么）

- 不实现 cell_gain 的回滚接口（PHY 幂等，直接重新下发旧值）
- 不实现白名单的 Web 管理界面（仅文件方式，SIGHUP 热更新）
- 不实现并发锁（假设运控台串行操作，Phase 1 不考虑并发）
- 不实现 audit.log 的压缩/归档策略

## 验收条件（可测试）

| # | 条件 | 测试用例 |
|---|------|---------|
| AC-01 | gain_db ∈ [-20, +20] 时才执行；超范围立即返回 ERR_PARAM_OUT_OF_RANGE | TC-02, TC-03, TC-06 |
| AC-02 | 只有 whitelist.txt 内的 cell_id 可下发；否则返回 ERR_NOT_IN_WHITELIST + audit denied | TC-04 |
| AC-03 | set_cell_gain() 返回 0 = 生效；返回 -1 = ERR_PHY_FAILURE | TC-05 |
| AC-04 | 所有操作（含拒绝、PHY 失败）均写入 audit.log | TC-01, TC-04, TC-05 |

## 待确认项（已解答）

| 问题 | 答案 |
|------|------|
| 白名单加载时机？ | 启动时加载 + SIGHUP 热更新，不是每次请求读文件 |
| 在线生效语义？ | set_cell_gain() 返回 0 即视为生效（教学简化，TTI 边界省略） |
| 审计字段范围？ | 所有操作（包含失败/拒绝）都记录，字段：cell_id/gain_db/result/operator |
| gain_db 来源？ | 命令行参数，atoi() 解析，调用方保证整数格式 |
