//
// Created by xyd on 2024/4/19.
//

#ifndef SIM_TRADER_SERVER_SPREED_STRUCT_H
#define SIM_TRADER_SERVER_SPREED_STRUCT_H
//
// Created by xyd on 2024/4/16.
//
#include "common_header.h"
#include "nlohmann/json.hpp"
#include "tick_common/tick_struct.h"
#include "spdlog/spdlog.h"
#include "tick_common/TradeDate.h"
#include "utils/tech.h"
#include "BarTopic.h"

#define LENGTH_OF_MINUTE 121
struct spreed_detail;
/// @brief Butterfly价格计算器
/// @details 封装了Butterfly的价格计算逻辑
enum class RoundType {
    CEIL,
    ROUND,
    FLOOR
};
enum SPREED_PRICE_CALC_TYPE {
    calc_type_a_mul_b = 1,
    calc_type_b_mul_a,
    calc_type_a_div_b,
    calc_type_b_div_a
};

int get_speed_volume_by_volume(int first_volume, int second_volume);

class ButterflyPriceCalculator {
public:
    /// @brief 腿1计价单位调整倍数
    /// @param multiple
    void setLeg1Multiple(int multiple);

    /// @brief 腿2计价单位调整倍数
    /// @param multiple
    void setLeg2Multiple(int multiple);

    /// @brief 根据腿1和腿2的价格,计算Butterfly的价格
    /// @param leg1Price
    /// @param leg1Ratio
    /// @param leg2Price
    /// @param leg2Ratio
    /// @return
    double calcButterflyPrice(double leg1Price, int leg1Ratio, double leg2Price, int leg2Ratio);

    inline void set_calc_type(SPREED_PRICE_CALC_TYPE type) {
        calc_type = type;
    }

    SPREED_PRICE_CALC_TYPE calc_type;
private:
    int m_leg1Multiple = 1;
    int m_leg2Multiple = 1;
};

class SpreadTraderTime {
public:
    struct TimeRange {
        string start;
        string end;
    };

    inline void set_time_range(const string &start, const string &end) {
        if (start == "21:00:00") {
            m_night_time_range.start = start;
            m_night_time_range.end = end;
        } else {
            m_time_range.emplace_back(TimeRange{start, end});
        }
    }

    [[nodiscard]] inline bool is_in_same_session(const string &bar_time,const string &tick_time) const {
        for (auto &range: m_time_range) {
            if (bar_time >= range.start && bar_time <= range.end) {
                if(tick_time >= range.start && tick_time <= range.end){
                    return true;
                }
            }
        }
        if (bar_time >= m_night_time_range.start && bar_time <= m_night_time_range.end) {
            if (tick_time >= m_night_time_range.start && tick_time <= m_night_time_range.end) {
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] inline bool is_minute_trade_time(const string &time) const {
        auto check_time = time;
        if (time <= "03:00:00") {
            check_time = fmt::format("{}:{}:00",
                                     std::stoi(time.substr(0, 2)) + 24,
                                     time.substr(2, 2));
        }
        for (auto &range: m_time_range) {
            if (check_time >= range.start && check_time < range.end) {
                return true;
            }
        }
        if (check_time >= m_night_time_range.start && check_time < m_night_time_range.end) {
            return true;
        }
        return false;
    }

private:
    vector<TimeRange> m_time_range;
    SpreadTraderTime::TimeRange m_night_time_range;


};

struct speed_code_config {
    void updatePriceFactor();

    void get_main_code();

    [[nodiscard]] int calc_volume(double first_volume, double second_volume) const {
        return static_cast<int>(round(std::min(first_volume * VolumeRatio,
                                               second_volume * VolumeRatio)));
    }

    string cn_name;
    string speed_code;
    string exchange;
    string symbol;
    string first_leg_code;
    string second_leg_code;
    int first_redio;
    int second_redio;
    double VolumeRatio;
    double HangRatio;
    /// @brief 价格显示因子
    /// @details 用于计算价格呈现的数值,例如真实值为2,则显示为2*m_priceFactor
    double m_leg1Factor = 1.0;
    double m_leg2Factor = 1.0;

    /// @brief 最小价格刻度
    /// @details 结合m_priceFactor,用于计算价格的最小变化单位
    /// @note 在Butterfly中,要考虑到两个腿的价格差,所以首先将m_priceFactor换算成一致的单位,然后再计算最小价格刻度
    int m_leg1IncrementUnit = 1;
    int m_leg2IncrementUnit = 1;

    /// @brief Butterfly产品本身的价格因子
    double m_priceFactor = 1.0;
    /// @brief Butterfly产品本身的最小价格刻度,取最大公因数
    double m_incrementUnit = 1.0;
    double PriceTick;
    int VolumeMultiple;
    ///交易时间段较短的合约的code，以此为主判断交易时间段
    string main_code;
    SpreadTraderTime m_trade_time;
    unordered_set<string> trade_minute_set{};
    ButterflyPriceCalculator m_priceCalculator;
};


struct spreed_tick {
    ///开始价格
    inline void calc_the_speed_tick() {
        if (code_detail->m_priceCalculator.calc_type == calc_type_a_mul_b ||
            code_detail->m_priceCalculator.calc_type == calc_type_b_mul_a) {
            ask_price = code_detail->m_priceCalculator.
                    calcButterflyPrice(first_leg_tick.ask_price, code_detail->first_redio,
                                       second_leg_tick.bid_price, code_detail->second_redio);
            bid_price = code_detail->m_priceCalculator.
                    calcButterflyPrice(first_leg_tick.bid_price, code_detail->first_redio,
                                       second_leg_tick.ask_price, code_detail->second_redio);
            last_price = code_detail->m_priceCalculator.
                    calcButterflyPrice(first_leg_tick.last_price, code_detail->first_redio,
                                       second_leg_tick.last_price, code_detail->second_redio);
            last_price = static_cast<int>(round(last_price / code_detail->m_incrementUnit)) *
                         code_detail->m_incrementUnit;
        } else {
            auto first_last_price = (first_leg_tick.ask_price + first_leg_tick.bid_price) / 2;
            auto second_last_price = (second_leg_tick.ask_price + second_leg_tick.bid_price) / 2;
            if (code_detail->m_priceCalculator.calc_type == calc_type_a_div_b) {
                last_price = local_string::Round(first_last_price / second_last_price, 2);
            } else if (code_detail->m_priceCalculator.calc_type == calc_type_b_div_a) {
                last_price = local_string::Round(second_last_price / first_last_price, 2);
            }
        }
        ask_volume = static_cast<int>(round(std::min(first_leg_tick.ask_volume * code_detail->HangRatio,
                                                     second_leg_tick.bid_volume * code_detail->HangRatio)));
        bid_volume = static_cast<int>(round(std::min(first_leg_tick.bid_volume * code_detail->HangRatio,
                                                     second_leg_tick.ask_volume * code_detail->HangRatio)));

        volume = static_cast<int>(round(std::min(first_leg_tick.volume * code_detail->VolumeRatio,
                                                 second_leg_tick.volume * code_detail->VolumeRatio)));
        if (open == 0) {
            open = last_price;
        }
        if (high == 0) {
            high = last_price;
        } else {
            high = std::max(high, last_price);
        }
        if (low == 0) {
            low = last_price;
        } else {
            low = std::min(low, last_price);
        }
    }

    [[nodiscard]] inline nlohmann::json to_json() const {
        double fd = 0;
        if (first_leg_tick.pre_settle_price != second_leg_tick.pre_settle_price) {
            auto pre_settle_price = code_detail->m_priceCalculator.
                    calcButterflyPrice(static_cast<int>(round(first_leg_tick.pre_settle_price)),
                                       code_detail->first_redio,
                                       static_cast<int>(round(second_leg_tick.pre_settle_price)),
                                       code_detail->second_redio);
            fd = (last_price - pre_settle_price) / pre_settle_price;
        }
        auto datetime = fmt::format("{}-{}-{} {}.000+08:00", first_leg_tick.action_day.substr(0, 4),
                                    first_leg_tick.action_day.substr(4, 2),
                                    first_leg_tick.action_day.substr(6, 2), first_leg_tick.update_time);
        return {
                {"Name",           code_detail->cn_name},
                {"InstId",         code_detail->speed_code},
                {"exchange",       "XYD"},
                {"T",              datetime},
                {"O",              open},
                {"L",              low},
                {"H",              high},
                {"C",              last_price},
                {"Fd",             fd},
                {"A",              ask_price},
                {"B",              bid_price},
                {"AV",             ask_volume},
                {"BV",             bid_volume},
                {"V",              volume},
                {"VolumeMultiple", code_detail->VolumeMultiple},
                {"PriceTick",      code_detail->PriceTick}
        };
    };

    string trade_date;
    double open{};
    double high{};
    double low{};
    double last_price;
    double ask_price;
    double bid_price;
    int64_t ask_volume;
    int64_t bid_volume;
    int64 volume;
    speed_code_config *code_detail;
    tick_detail_info first_leg_tick;
    tick_detail_info second_leg_tick;

};

struct spreed_tick_with_leg {
    string trade_date;
    string act_date;
    string code;
    double last_price{};
    int64_t Volume{};
    string update_time;
    int milliseconds{};
    int seconds{};
    double leg1_ask_price{};
    double leg1_bid_price{};
    double leg2_ask_price{};
    double leg2_bid_price{};
    double leg1_last_price{};
    int64_t leg1_volume{};
    double leg1_money{};
    int64_t leg1_open_interest{};
    string leg1_code;
    string leg1_exchange;

    double leg2_last_price{};
    int64_t leg2_volume{};
    double leg2_money{};
    int64_t leg2_open_interest{};
    string leg2_code;
    string leg2_exchange;
};

struct spreed_minute_array_tick {
    inline void fill_tick_detail_info() {
        if (first_leg_tick_array[1].code.empty()) {
            int index = 1;
            for (; index < LENGTH_OF_MINUTE; index++) {
                if (!first_leg_tick_array[index].code.empty()) {
                    break;
                }
            }
            if (index != LENGTH_OF_MINUTE) {
                for (int i = 1; i < index; i++) {
                    first_leg_tick_array[i] = first_leg_tick_array[index];
                }
            }
        }
        if (first_leg_tick_array[0].code.empty() && !first_leg_tick_array[1].code.empty()) {
            first_leg_tick_array[0] = first_leg_tick_array[1];
        }
        if (second_leg_tick_array[1].code.empty()) {
            int index = 1;
            for (; index < LENGTH_OF_MINUTE; index++) {
                if (!second_leg_tick_array[index].code.empty()) {
                    break;
                }
            }
            if (index != LENGTH_OF_MINUTE) {
                for (int i = 1; i < index; i++) {
                    second_leg_tick_array[i] = second_leg_tick_array[index];
                }
            }
        }
        if (second_leg_tick_array[0].code.empty() && !second_leg_tick_array[1].code.empty()) {
            second_leg_tick_array[0] = second_leg_tick_array[1];
        }
        for (int i = 1; i < LENGTH_OF_MINUTE; i++) {
            if (first_leg_tick_array[i].code.empty()) {
                first_leg_tick_array[i] = first_leg_tick_array[i - 1];
                first_leg_tick_array[i].millisecond = i % 2 * 500;
                first_leg_tick_array[i].update_sec = int(i / 2);
            }
            if (second_leg_tick_array[i].code.empty()) {
                second_leg_tick_array[i] = second_leg_tick_array[i - 1];
                second_leg_tick_array[i].millisecond = i % 2 * 500;
                second_leg_tick_array[i].update_sec = int(i / 2);
            }
        }
        for (int i = LENGTH_OF_MINUTE - 1; i >= 0; i--) {
            if (i == 0) {
                first_leg_tick_array[i].volume = 0;
                first_leg_tick_array[i].money = 0;
                first_leg_tick_array[i].open_interest = 0;

                second_leg_tick_array[i].volume = 0;
                second_leg_tick_array[i].money = 0;
                second_leg_tick_array[i].open_interest = 0;
            } else {
                first_leg_tick_array[i].volume =
                        first_leg_tick_array[i].volume - first_leg_tick_array[i - 1].volume;
                first_leg_tick_array[i].money =
                        first_leg_tick_array[i].money - first_leg_tick_array[i - 1].money;
                first_leg_tick_array[i].open_interest =
                        first_leg_tick_array[i].open_interest - first_leg_tick_array[i - 1].open_interest;

                second_leg_tick_array[i].volume =
                        second_leg_tick_array[i].volume - second_leg_tick_array[i - 1].volume;
                second_leg_tick_array[i].money =
                        second_leg_tick_array[i].money - second_leg_tick_array[i - 1].money;
                second_leg_tick_array[i].open_interest =
                        second_leg_tick_array[i].open_interest - second_leg_tick_array[i - 1].open_interest;
            }
        }
    }

    void fit_tick(const tick_detail_info &tick, std::array<tick_detail_info, LENGTH_OF_MINUTE> &tick_array) {
        auto second_str = tick.update_time.substr(6, 2);
        if (tick.update_time.substr(0, 5) != cur_minute && !cur_minute.empty()) {
            tick_array[LENGTH_OF_MINUTE - 1] = tick;
            tick_array[LENGTH_OF_MINUTE - 1].millisecond = 0;
            tick_array[LENGTH_OF_MINUTE - 1].update_sec = 0;
        } else {
            auto second = std::stoi(second_str);
            if (tick.millisecond < 499) {
                tick_array[2 * second] = tick;
                tick_array[2 * second].millisecond = 0;
                tick_array[2 * second].update_sec = second;
            } else {
                tick_array[2 * second + 1] = tick;
                tick_array[2 * second + 1].millisecond = 500;
                tick_array[2 * second + 1].update_sec = second;
            }
        }
    }

    void fit_tick(const tick_detail_info &tick) {
        if (tick.code == code_detail->first_leg_code) {
            last_first_leg_tick = tick;
            fit_tick(tick, first_leg_tick_array);
        } else {
            last_second_leg_tick = tick;
            fit_tick(tick, second_leg_tick_array);
        }
    }

    inline spreed_tick_with_leg calc_the_speed_tick(const int index) {
        spreed_tick_with_leg spreed_tick;
        auto &first_leg_tick = first_leg_tick_array[index];
        auto &second_leg_tick = second_leg_tick_array[index];
        if (code_detail->m_priceCalculator.calc_type == calc_type_a_mul_b ||
            code_detail->m_priceCalculator.calc_type == calc_type_b_mul_a) {
            if (first_leg_tick.ask_price == 0) {
                first_leg_tick.ask_price = first_leg_tick.last_price;
            }
            if (first_leg_tick.bid_price == 0) {
                first_leg_tick.bid_price = first_leg_tick.last_price;
            }
            if (second_leg_tick.ask_price == 0) {
                second_leg_tick.ask_price = second_leg_tick.last_price;
            }
            if (second_leg_tick.bid_price == 0) {
                second_leg_tick.bid_price = second_leg_tick.last_price;
            }
            auto ask_price = code_detail->m_priceCalculator.
                    calcButterflyPrice(first_leg_tick.ask_price, code_detail->first_redio,
                                       second_leg_tick.bid_price, code_detail->second_redio);
            auto bid_price = code_detail->m_priceCalculator.
                    calcButterflyPrice(first_leg_tick.bid_price, code_detail->first_redio,
                                       second_leg_tick.ask_price, code_detail->second_redio);
            spreed_tick.last_price = (ask_price + bid_price) / 2;
            spreed_tick.last_price =
                    static_cast<int>(std::ceil(round(spreed_tick.last_price / (code_detail->PriceTick / 2)))) *
                    (code_detail->PriceTick / 2);
        } else {
            auto first_last_price = (first_leg_tick.ask_price + first_leg_tick.bid_price) / 2;
            auto second_last_price = (second_leg_tick.ask_price + second_leg_tick.bid_price) / 2;
            if (code_detail->m_priceCalculator.calc_type == calc_type_a_div_b) {
                spreed_tick.last_price = local_string::Round(first_last_price / second_last_price, 2);
            } else if (code_detail->m_priceCalculator.calc_type == calc_type_b_div_a) {
                spreed_tick.last_price = local_string::Round(second_last_price / first_last_price, 2);
            }
        }
        spreed_tick.Volume = static_cast<int>(round(std::min(first_leg_tick.volume, second_leg_tick.volume)));
        spreed_tick.code = code_detail->speed_code;
        spreed_tick.update_time = first_leg_tick.update_time;
        spreed_tick.seconds = first_leg_tick.update_sec;
        spreed_tick.milliseconds = first_leg_tick.millisecond;
        spreed_tick.leg1_code = first_leg_tick.code;
        spreed_tick.leg1_exchange = first_leg_tick.exchange;
        spreed_tick.leg1_last_price = first_leg_tick.last_price;
        spreed_tick.leg1_open_interest = first_leg_tick.open_interest;
        spreed_tick.leg1_volume = first_leg_tick.volume;
        spreed_tick.leg1_money = first_leg_tick.money;
        spreed_tick.leg2_code = second_leg_tick.code;
        spreed_tick.leg2_exchange = second_leg_tick.exchange;
        spreed_tick.leg2_last_price = second_leg_tick.last_price;
        spreed_tick.leg2_open_interest = second_leg_tick.open_interest;
        spreed_tick.leg2_volume = second_leg_tick.volume;
        spreed_tick.leg2_money = second_leg_tick.money;
        spreed_tick.trade_date = first_leg_tick.trade_day;
        spreed_tick.act_date = first_leg_tick.action_day;

        spreed_tick.leg1_ask_price = first_leg_tick.ask_price;
        spreed_tick.leg1_bid_price = first_leg_tick.bid_price;
        spreed_tick.leg2_ask_price = second_leg_tick.ask_price;
        spreed_tick.leg2_bid_price = second_leg_tick.bid_price;
        return spreed_tick;
    }

    void clear_tick_array() {
        cur_minute = "";

        for (auto &tick: first_leg_tick_array) {
            tick.code.clear();
        }
        first_leg_tick_array[0] = last_first_leg_tick;
        for (auto &tick: second_leg_tick_array) {
            tick.code.clear();
        }
        second_leg_tick_array[0] = last_second_leg_tick;
    }

    inline shared_ptr<std::list<spreed_tick_with_leg>> dump_all_tick() {
        auto spreed_tick_array = std::make_shared<std::list<spreed_tick_with_leg>>();
        fill_tick_detail_info();
        for (int i = 1; i < LENGTH_OF_MINUTE; i++) {
            spreed_tick_array->push_back(calc_the_speed_tick(i));
        }
        return spreed_tick_array;
    }

    string cur_minute;
    tick_detail_info last_first_leg_tick;
    tick_detail_info last_second_leg_tick;
    speed_code_config *code_detail;
    std::array<tick_detail_info, LENGTH_OF_MINUTE> first_leg_tick_array;
    std::array<tick_detail_info, LENGTH_OF_MINUTE> second_leg_tick_array;
};

[[nodiscard]] unordered_map<string, speed_code_config> init_spead_code_config_map(const string &type = "");

[[nodiscard]] unordered_map<string, speed_code_config> init_history_speed_code_config_map(const string &trade_date);
[[nodiscard]] unordered_map<string, speed_code_config> init_spead_code_config_map(const string &trade_date);

[[nodiscard]] unordered_map<topic::SpreedSymbol, speed_code_config> init_speed_code_config_map(const string &type = "");

#endif //SIM_TRADER_SERVER_SPREED_STRUCT_H
