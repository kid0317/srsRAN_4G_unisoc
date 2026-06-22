/**
 * cell_gain.h — 演示用头文件
 *
 * 包含：
 *   - 错误码定义
 *   - PHY 层接口（依赖注入，方便单测）
 *   - 手工 MockPhyLayer（含 call_count，验证"白名单拒绝时 PHY 未被调用"）
 *   - cmd_cell_gain 函数声明
 */
#pragma once
#include <cstdint>

// ============================================================
// 增益范围常量（[-20, +20] dB，符合工业专网实际规格）
// ============================================================
static const int32_t GAIN_DB_MIN = -20;
static const int32_t GAIN_DB_MAX =  20;

// ============================================================
// 错误码
// ============================================================
static const int ERR_NOT_IN_WHITELIST   = -1001;
static const int ERR_PARAM_OUT_OF_RANGE = -1002;
static const int ERR_PHY_FAILURE        = -1003;

// ============================================================
// PHY 层抽象接口（依赖注入，便于 Mock）
// ============================================================
class PhyLayer {
public:
    virtual ~PhyLayer() = default;
    virtual int set_cell_gain(int32_t gain_db) = 0;
};

// ============================================================
// 手工 MockPhyLayer（比 gmock 更直观——课堂教学首选）
//
// call_count 是关键：验证"白名单/范围校验失败时 PHY 根本未被调用"
// ============================================================
class MockPhyLayer : public PhyLayer {
public:
    int mock_return_value = 0;  // 可配置：0=成功，-1=CELL_NOT_ACTIVE
    int call_count        = 0;  // 调用计数：0 表示 PHY 未被触碰

    int set_cell_gain(int32_t /*gain_db*/) override {
        call_count++;
        return mock_return_value;
    }

    void reset() {
        call_count        = 0;
        mock_return_value = 0;
    }
};

// ============================================================
// 被测函数声明
//
// 参数说明：
//   cell_id       — 目标小区 ID
//   gain_db       — 目标增益（dB），必须在 [GAIN_DB_MIN, GAIN_DB_MAX]
//   phy           — PHY 层（测试时传 MockPhyLayer）
//   whitelist_path — 白名单文件路径（每行一个 cell_id）
//   audit_log_path — 审计日志路径（追加写入）
//
// 调用顺序（fail-fast）：范围检查 → 白名单 → PHY 调用 → 审计
// ============================================================
int cmd_cell_gain(uint32_t     cell_id,
                  int32_t      gain_db,
                  PhyLayer*    phy,
                  const char*  whitelist_path,
                  const char*  audit_log_path);
