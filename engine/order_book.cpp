#include <cstdint>
#include <map>
#include <deque>
#include <functional>
#include <algorithm>
#include <optional>
#include <mutex>
#include <condition_variable>
#include <optional>
#include <queue>

enum class Side {
	Buy,
	Sell,
};

struct Order {
	std::uint64_t id;
	Side side;
	std::uint64_t price;
	std::uint64_t quantity;
};

struct Spread {
    std::optional<std::uint64_t> Pb;
    std::optional<std::uint64_t> Pa;
    std::optional<std::uint64_t> Qa;
    std::optional<std::uint64_t> Qb;
};

struct Event {
    std::uint64_t order_id;
    std::uint64_t price;
    std::uint64_t quantity;
};

struct Fill {
    std::uint64_t maker_id;
    std::uint64_t taker_id;
    Side taker_side;
    std::uint64_t price;
    std::uint64_t quantity;
};

using FillCallback = std::function<void(const Fill&)>;

bool is_valid(Side side) {
    return side == Side::Buy || side == Side::Sell;
}

bool is_valid_limit_order(const Order& order) {
    return is_valid(order.side) && order.quantity > 0 && order.price > 0;
}

class OrderBook{
    private:
        std::map<std::uint64_t, std::deque<Order>, std::greater<std::uint64_t>> bids_;
        std::map<std::uint64_t, std::deque<Order>> asks_;
        std::map<std::uint64_t, std::uint64_t> id_price_;
        std::uint64_t cur_id = 1;
        std::queue<Spread> market_state_;
        std::mutex mtx;
        std::condition_variable cv_;
        bool closed=false;

    public:
        void push(const Spread& spd) {
            {
                std::lock_guard<std::mutex> lock(mtx);
                market_state_.push(spd);
            }
            cv_.notify_one();
        }
        std::optional<Spread> pop_market_state() {
            std::unique_lock<std::mutex> lock(mtx);
            cv_.wait(lock, [this] {return !market_state_.empty();});
            if (market_state_.empty()): {return std::null;}
            Spread spd = market_state.front();
            market_state_.pop();
            return spd;
        }
        bool addOrder(const Order& order){
            if (!is_valid_limit_order(order) || id_price_.find(order.id) != id_price_.end()){
                return false;
            }
            id_price_[order.id] = order.price;

            if (order.side==Side::Buy){
                bids_[order.price].push_back(order);
            } else {
                asks_[order.price].push_back(order);
            }
            market_state_.push(Spread bookState())
            return true;
        }
        bool cancelOrder(std::uint64_t id){
            auto id_it = id_price_.find(id);
            if (id_it == id_price_.end()){
                return false;
            }

            const auto price = id_it->second;

            auto ask_level_it = asks_.find(price);
            if (ask_level_it != asks_.end()) {
                auto& orders = ask_level_it->second;

                for (auto it = orders.begin(); it != orders.end(); ++it){
                    if (it->id == id){
                        orders.erase(it);

                        if (orders.empty()){
                            asks_.erase(ask_level_it);
                        }

                        id_price_.erase(id_it);
                        return true;
                    }
                }
            }

            auto bid_level_it = bids_.find(price);
            if (bid_level_it != bids_.end()) {
                auto& orders = bid_level_it->second;

                for (auto it = orders.begin(); it != orders.end(); ++it){
                    if (it->id == id){
                        orders.erase(it);

                        if (orders.empty()){
                            bids_.erase(bid_level_it);
                        }

                        id_price_.erase(id_it);
                        return true;
                    }
                }
            }
            return false;
        }
        bool receiveOrder(Side side, std::uint64_t price, std::uint64_t quantity){
            Order order = Order{cur_id, side, price, quantity};
            cur_id += 1;
            return matchOrder(order);
        }
        bool matchOrder(Order incoming){
            if (!is_valid_limit_order(incoming)){
                return false;
            }
            if (incoming.side==Side::Sell) {
                while (incoming.quantity > 0 && ! bids_.empty()){
                    auto price_lvl = bids_.begin();
                    const auto best_price = price_lvl->first;
                    
                    if (incoming.price>best_price){
                        break;
                    }

                    auto& pending_orders = price_lvl->second;
                    Order& pending = pending_orders.front();

                    auto trade_quantity = std::min(incoming.quantity, pending.quantity);

                    incoming.quantity -= trade_quantity;
                    pending.quantity -= trade_quantity;

                    if (pending.quantity==0){
                        id_price_.erase(pending.id);
                        pending_orders.pop_front();
                    }
                    if (pending_orders.empty()){
                        bids_.erase(price_lvl);
                    }

                }
                if (incoming.quantity>0){
                    return addOrder(incoming);
                }
                return true;
            }
            if (incoming.side==Side::Buy) {
                while (incoming.quantity > 0 && ! asks_.empty()){
                    auto price_lvl = asks_.begin();
                    const auto best_price = price_lvl->first;
                    
                    if (incoming.price<best_price){
                        break;
                    }

                    auto& pending_orders = price_lvl->second;
                    Order& pending = pending_orders.front();

                    auto trade_quantity = std::min(incoming.quantity, pending.quantity);

                    incoming.quantity -= trade_quantity;
                    pending.quantity -= trade_quantity;

                    if (pending.quantity==0){
                        id_price_.erase(pending.id);
                        pending_orders.pop_front();
                    }
                    if (pending_orders.empty()){
                        asks_.erase(price_lvl);
                    }

                }
                if (incoming.quantity>0){
                    return addOrder(incoming);
                }
                return true;
            }
            return false;
        } 
        Spread bookState() const {
            Spread current;
            if (!bids_.empty()){
                current.Pb = bids_.begin()->first;
                const auto& orders = bids_.begin()->second;
                std::uint64_t cQb = 0;

                for (const auto& order:orders){
                    cQb += order.quantity;
                }
                current.Qb = cQb;
            }
            if (!asks_.empty()){
                current.Pa = asks_.begin()->first;
                const auto& orders = asks_.begin()->second;
                std::uint64_t cQa = 0;

                for (const auto& order:orders){
                    cQa += order.quantity;
                }
                current.Qa = cQa;
            }
            return current;
        }
};
