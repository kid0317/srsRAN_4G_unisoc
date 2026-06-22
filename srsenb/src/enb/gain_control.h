/**
 * gain_control.h — 教学用 stub 头文件
 *
 * 作用：为演示二D TDD 提供可编译的 PHY 层接口声明。
 *
 * 注意：srsRAN_4G 真实增益控制在 srsenb/src/radio/radio.cc（tx_gain/rx_gain 接口）。
 * 此文件是课堂演示为教学目的添加的简化接口，不属于 srsRAN_4G 原有代码。
 */
#pragma once
#include <cstdint>

/**
 * PHY 层增益控制接口（教学简化）
 *
 * 真实接口：radio->set_tx_gain(float gain)，接受 float，位于 radio.cc
 * 教学简化：整数 dB 步进，阻塞调用，返回 0=成功 / -1=失败
 */
class PhyLayer {
public:
    virtual ~PhyLayer() = default;
    virtual int set_cell_gain(int32_t gain_db) = 0;
};
