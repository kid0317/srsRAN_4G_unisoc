/**
 * test_cell_gain.cc — TDD Phase 1 RED
 *
 * 规则：此文件在 Phase 2 GREEN 阶段不允许被 AI 修改验收语义。
 * 覆盖六类场景（K-05 基线）：
 *   TC-01  正常路径（happy path）
 *   TC-02  范围越界上界（gain_db > 20）
 *   TC-03  范围越界下界（gain_db < -20）
 *   TC-04  白名单拒绝
 *   TC-05  PHY 失败
 *   TC-06  边界值（-20 和 +20 都合法）
 */

#include <gtest/gtest.h>
#include "cell_gain.h"
#include <fstream>
#include <cstdio>
#include <string>

// ============================================================
// 测试夹具
// ============================================================
class CellGainTest : public ::testing::Test {
protected:
    MockPhyLayer mock_phy;
    const char* whitelist_path  = "/tmp/cg_test_whitelist.txt";
    const char* audit_log_path  = "/tmp/cg_test_audit.log";

    void SetUp() override {
        mock_phy.reset();
        // 白名单：cell 1 和 2 合法
        std::ofstream wl(whitelist_path);
        wl << "1\n2\n";
        wl.close();
        std::remove(audit_log_path);
    }

    void TearDown() override {
        std::remove(whitelist_path);
        std::remove(audit_log_path);
    }

    std::string last_audit_line() {
        std::ifstream f(audit_log_path);
        std::string line, last;
        while (std::getline(f, line)) { last = line; }
        return last;
    }
};

// ============================================================
// TC-01  正常路径：白名单内 cell + 合法 gain_db
// ============================================================
TEST_F(CellGainTest, TC01_HappyPath_ValidCellAndGain) {
    int ret = cmd_cell_gain(1, 10, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, 0);
    EXPECT_EQ(mock_phy.call_count, 1);                                 // PHY 被调用一次
    EXPECT_NE(last_audit_line().find("result=success"), std::string::npos);
    EXPECT_NE(last_audit_line().find("cell_id=1"),      std::string::npos);
    EXPECT_NE(last_audit_line().find("gain_db=10"),     std::string::npos);
}

// ============================================================
// TC-02  范围越界（上界）：gain_db > 20
// ============================================================
TEST_F(CellGainTest, TC02_GainOutOfRange_TooHigh) {
    int ret = cmd_cell_gain(1, 25, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, ERR_PARAM_OUT_OF_RANGE);
    EXPECT_EQ(mock_phy.call_count, 0);  // PHY 根本未被触碰
}

// ============================================================
// TC-03  范围越界（下界）：gain_db < -20
// ============================================================
TEST_F(CellGainTest, TC03_GainOutOfRange_TooLow) {
    int ret = cmd_cell_gain(1, -25, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, ERR_PARAM_OUT_OF_RANGE);
    EXPECT_EQ(mock_phy.call_count, 0);
}

// ============================================================
// TC-04  白名单拒绝：cell_id 不在白名单
// ============================================================
TEST_F(CellGainTest, TC04_WhitelistDenied_UnknownCell) {
    int ret = cmd_cell_gain(999, 10, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, ERR_NOT_IN_WHITELIST);
    EXPECT_EQ(mock_phy.call_count, 0);  // 拒绝操作不应触达 PHY
    EXPECT_NE(last_audit_line().find("result=denied"), std::string::npos);
}

// ============================================================
// TC-05  PHY 失败：PHY 返回 -1（CELL_NOT_ACTIVE）
// ============================================================
TEST_F(CellGainTest, TC05_PhyFailure_CellNotActive) {
    mock_phy.mock_return_value = -1;

    int ret = cmd_cell_gain(1, 5, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, ERR_PHY_FAILURE);
    EXPECT_EQ(mock_phy.call_count, 1);  // PHY 被调用（失败时也必须有审计）
    EXPECT_NE(last_audit_line().find("result=phy_error"), std::string::npos);
}

// ============================================================
// TC-06  边界值：-20 和 +20 均为合法值（应成功）
// ============================================================
TEST_F(CellGainTest, TC06_BoundaryValue_MinGain) {
    int ret = cmd_cell_gain(1, GAIN_DB_MIN, &mock_phy, whitelist_path, audit_log_path);
    EXPECT_EQ(ret, 0);
    EXPECT_EQ(mock_phy.call_count, 1);
}

TEST_F(CellGainTest, TC06_BoundaryValue_MaxGain) {
    int ret = cmd_cell_gain(2, GAIN_DB_MAX, &mock_phy, whitelist_path, audit_log_path);
    EXPECT_EQ(ret, 0);
    EXPECT_EQ(mock_phy.call_count, 1);
}
