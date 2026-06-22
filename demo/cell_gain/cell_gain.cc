/**
 * cell_gain.cc — cmd_cell_gain 实现
 *
 * 调用顺序（fail-fast 原则）：
 *   范围检查 → 白名单 → PHY 调用 → 审计
 *
 * 最小实现（Phase 2 GREEN），Phase 3 REFACTOR 会提取独立函数。
 */
#include "cell_gain.h"

#include <fstream>

static bool is_cell_in_whitelist(uint32_t cell_id, const char* whitelist_path) {
    std::ifstream f(whitelist_path);
    uint32_t id;
    while (f >> id) {
        if (id == cell_id) return true;
    }
    return false;
}

// 审计字段格式（固定，下游解析工具依赖此格式）：
//   cell_id=<uint>  gain_db=<int>  result=<success|denied|phy_error>  operator=<str>
static void write_audit_log(uint32_t cell_id,
                            int32_t  gain_db,
                            const char* result,
                            const char* audit_log_path) {
    std::ofstream f(audit_log_path, std::ios::app);
    f << "cell_id=" << cell_id
      << " gain_db=" << gain_db
      << " result="  << result
      << " operator=rf_engineer\n";
}

int cmd_cell_gain(uint32_t    cell_id,
                  int32_t     gain_db,
                  PhyLayer*   phy,
                  const char* whitelist_path,
                  const char* audit_log_path) {
    // Step 1：范围检查（cheapest，先 fail-fast）
    if (gain_db < GAIN_DB_MIN || gain_db > GAIN_DB_MAX) {
        return ERR_PARAM_OUT_OF_RANGE;
    }

    // Step 2：白名单校验（涉及文件 I/O，放范围检查后）
    if (!is_cell_in_whitelist(cell_id, whitelist_path)) {
        write_audit_log(cell_id, gain_db, "denied", audit_log_path);
        return ERR_NOT_IN_WHITELIST;
    }

    // Step 3：PHY 调用（阻塞返回即生效，教学简化语义）
    int phy_ret = phy->set_cell_gain(gain_db);

    // Step 4：审计（所有 PHY 结果必须记录，包括失败）
    write_audit_log(cell_id, gain_db,
                    phy_ret == 0 ? "success" : "phy_error",
                    audit_log_path);

    return phy_ret == 0 ? 0 : ERR_PHY_FAILURE;
}
