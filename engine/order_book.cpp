#include <cstdint>
#include <map>
#include <deque>
#include <functional>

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

    bool addOrder(const Order& order){
        Side side = order.side;

        if (!is_valid_limit_order(order)){
            return false;
        }

        if (side==Side::Buy){
            asks_[order.price].push_back(order)
        } else {
            bids_[order.price].push_back(order)
        }
        return true;
    }

}