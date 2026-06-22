# cell_gain 测试摘要

> 此文件为演示二G 准出报告的参考证据，由演示二D 测试结果产出。

## 测试套件概况

| 项目 | 数值 |
|------|------|
| 测试框架 | gtest 1.14 + 手工 MockPhyLayer |
| 运行时间 | 0 ms |
| 总用例数 | 7 |
| PASS | 7 |
| FAIL | 0 |

## 场景覆盖情况

| 场景 | 用例 | 结果 |
|------|------|------|
| 正常路径 | TC01_HappyPath_ValidCellAndGain | ✅ PASS |
| 范围越界（上） | TC02_GainOutOfRange_TooHigh | ✅ PASS |
| 范围越界（下） | TC03_GainOutOfRange_TooLow | ✅ PASS |
| 白名单拒绝 | TC04_WhitelistDenied_UnknownCell | ✅ PASS |
| PHY 失败 | TC05_PhyFailure_CellNotActive | ✅ PASS |
| 边界值（-20） | TC06_BoundaryValue_MinGain | ✅ PASS |
| 边界值（+20） | TC06_BoundaryValue_MaxGain | ✅ PASS |

## 关键验证点

- TC-04：验证 `mock_phy.call_count == 0`——白名单拒绝时 PHY **根本未被调用**（防御性安全）
- TC-02/TC-03：下界和上界均覆盖——下界是最常被漏掉的场景
- TC-05：PHY 失败时 audit.log 仍有 `result=phy_error` 条目（K-04 Anti-pattern 已防护）

## 覆盖率（gcov）

运行以下命令生成真实覆盖率数据供准出报告使用：
```bash
cd demo/cell_gain
cmake -S . -B build-cov -DENABLE_COVERAGE=ON
cmake --build build-cov && ./build-cov/test_cell_gain
gcov build-cov/CMakeFiles/cell_gain_impl.dir/cell_gain.cc.gcno
```
