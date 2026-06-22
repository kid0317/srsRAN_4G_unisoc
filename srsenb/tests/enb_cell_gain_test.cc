/**
 * enb_cell_gain_test.cc
 *
 * TDD 演示用测试文件 — 第四课·节点四演示二D
 *
 * Phase 1 RED：此文件由 AI 在 TDD Phase 1 中生成
 * Phase 2 GREEN：AI 编写 enb.cc 中的实现使测试通过
 * Phase 3 REFACTOR：AI 在测试全绿前提下重构实现代码
 *
 * 覆盖 K-05 测试基线中的 6 类场景（TC-01~TC-06）
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <fstream>
#include <cstdio>

// ============================================================
// 错误码定义（与实现文件共享）
// ============================================================
#define ERR_NOT_IN_WHITELIST    -1001
#define ERR_PARAM_OUT_OF_RANGE  -1002
#define ERR_PHY_FAILURE         -1003

// ============================================================
// PHY 层 Mock（模拟 phch_worker.cc 中的 set_cell_gain）
// ============================================================
class PhyLayer {
public:
    virtual ~PhyLayer() = default;
    virtual int set_cell_gain(uint32_t cell_id, int32_t gain_db) = 0;
};

class MockPhyLayer : public PhyLayer {
public:
    MOCK_METHOD(int, set_cell_gain, (uint32_t cell_id, int32_t gain_db), (override));
};

// ============================================================
// 被测函数声明（实现在 enb.cc Phase 2 中由 AI 完成）
// ============================================================
extern "C" int cmd_cell_gain(uint32_t cell_id, int32_t gain_db,
                              PhyLayer* phy,
                              const std::string& whitelist_path,
                              const std::string& audit_log_path);

// ============================================================
// 测试夹具
// ============================================================
class CellGainTest : public ::testing::Test {
protected:
    MockPhyLayer mock_phy;
    std::string whitelist_path  = "/tmp/test_gain_whitelist.txt";
    std::string audit_log_path  = "/tmp/test_audit.log";

    void SetUp() override {
        // 创建白名单文件：cell_id 1 和 2 在白名单内
        std::ofstream wl(whitelist_path);
        wl << "1\n2\n";
        wl.close();
        // 清理上次测试的审计日志
        std::remove(audit_log_path.c_str());
    }

    void TearDown() override {
        std::remove(whitelist_path.c_str());
        std::remove(audit_log_path.c_str());
    }

    // 读取审计日志最后一行
    std::string last_audit_line() {
        std::ifstream f(audit_log_path);
        std::string line, last;
        while (std::getline(f, line)) { last = line; }
        return last;
    }
};

// ============================================================
// TC-01 Happy Path：白名单内 cell + 合法 gain_db
// ============================================================
TEST_F(CellGainTest, TC01_HappyPath_ValidCellAndGain) {
    EXPECT_CALL(mock_phy, set_cell_gain(1, 10)).WillOnce(::testing::Return(0));

    int ret = cmd_cell_gain(1, 10, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, 0);
    EXPECT_NE(last_audit_line().find("result=success"), std::string::npos);
}

// ============================================================
// TC-02 参数合法性：gain_db 超出范围
// ============================================================
TEST_F(CellGainTest, TC02_GainOutOfRange_TooHigh) {
    // PHY 不应被调用
    EXPECT_CALL(mock_phy, set_cell_gain(::testing::_, ::testing::_)).Times(0);

    int ret = cmd_cell_gain(1, 50, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, ERR_PARAM_OUT_OF_RANGE);
    // 参数非法不计入审计（视安全策略）
}

TEST_F(CellGainTest, TC02_GainOutOfRange_TooLow) {
    EXPECT_CALL(mock_phy, set_cell_gain(::testing::_, ::testing::_)).Times(0);

    int ret = cmd_cell_gain(1, -35, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, ERR_PARAM_OUT_OF_RANGE);
}

// ============================================================
// TC-03 权限白名单拒绝：cell_id 不在白名单
// ============================================================
TEST_F(CellGainTest, TC03_WhitelistDenied_UnknownCell) {
    EXPECT_CALL(mock_phy, set_cell_gain(::testing::_, ::testing::_)).Times(0);

    int ret = cmd_cell_gain(999, 10, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, ERR_NOT_IN_WHITELIST);
    // 拒绝操作必须写审计：result=denied
    EXPECT_NE(last_audit_line().find("result=denied"), std::string::npos);
}

// ============================================================
// TC-04 PHY 失败：PHY 返回 -1（CELL_NOT_ACTIVE）
// ============================================================
TEST_F(CellGainTest, TC04_PhyFailure_CellNotActive) {
    EXPECT_CALL(mock_phy, set_cell_gain(1, 5)).WillOnce(::testing::Return(-1));

    int ret = cmd_cell_gain(1, 5, &mock_phy, whitelist_path, audit_log_path);

    EXPECT_EQ(ret, ERR_PHY_FAILURE);
    // PHY 失败必须写审计：result=phy_error
    EXPECT_NE(last_audit_line().find("result=phy_error"), std::string::npos);
}

// ============================================================
// TC-05 边界值：gain_db = -30 和 +30（合法边界）
// ============================================================
TEST_F(CellGainTest, TC05_BoundaryValue_MinGain) {
    EXPECT_CALL(mock_phy, set_cell_gain(1, -30)).WillOnce(::testing::Return(0));
    EXPECT_EQ(cmd_cell_gain(1, -30, &mock_phy, whitelist_path, audit_log_path), 0);
}

TEST_F(CellGainTest, TC05_BoundaryValue_MaxGain) {
    EXPECT_CALL(mock_phy, set_cell_gain(1, 30)).WillOnce(::testing::Return(0));
    EXPECT_EQ(cmd_cell_gain(1, 30, &mock_phy, whitelist_path, audit_log_path), 0);
}

// ============================================================
// TC-06 审计字段完整性
// ============================================================
TEST_F(CellGainTest, TC06_AuditLog_ContainsRequiredFields) {
    EXPECT_CALL(mock_phy, set_cell_gain(2, 15)).WillOnce(::testing::Return(0));
    cmd_cell_gain(2, 15, &mock_phy, whitelist_path, audit_log_path);

    std::string audit = last_audit_line();
    // 审计记录必须包含：cell_id / gain_db / result / operator（时间戳自动生成不检查格式）
    EXPECT_NE(audit.find("cell_id=2"), std::string::npos);
    EXPECT_NE(audit.find("gain_db=15"), std::string::npos);
    EXPECT_NE(audit.find("result=success"), std::string::npos);
    EXPECT_NE(audit.find("operator="), std::string::npos);
}

// ============================================================
// main
// ============================================================
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
