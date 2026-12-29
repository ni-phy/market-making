#include "../engine/order_book.cpp"
#include <cmath>

class MarketMaker{
    private:
        OrderBook book;

        Spread spread = book.bookState();

        void PlaceOrder(float quant, float risk_ave, float vol, float k, float time){
            spread = book.bookState();

            const double qa = static_cast<double>(*spread.Qa);
            const double qb = static_cast<double>(*spread.Qb);
            const double tot_quant = qa+qb;

            if (tot_quant<=0.0){
                return;
            }

            const double imbalance = qb/(qa+qb);
            double wmid = spread.Pb * (1 - imbalance) + spread.Pa * imbalance;

            double reserve_p = wmid - quant * risk_ave * vol * time;
            double half_spd = 0.5 * risk_ave * vol * time - (1/risk_ave) * std::log(1 + risk_ave/k); 

            int buy_price = round(reserve_p - half_spd);
            int sell_price = round(reserve_p + half_spd);

            if (buy_price <= 0 || sell_price <= 0) {
                return;
            }

            book.receiveOrder(Side::Buy, buy_price, 1);
            book.receiveOrder(Side::Sell, sell_price, 1);
        }
};