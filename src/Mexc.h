#ifndef _MEXC_INC_
#define _MEXC_INC_

#include "Streamer.h"

class Mexc : public RemoteDataSource
{
   public:
    Mexc() = default;
    Mexc(const Mexc&) = delete;
    Mexc(Mexc&&) = delete;
    Mexc(const Host& host, const Port& port, const APIKey& api_key, const Prefix& prefix);
    ~Mexc() override = default;

    TopOfBookList GetTopOfBookAndLastClose() override;
    std::vector<StockDataRecord> GetMostRecentTickerData(const std::string& symbol,
                                                         std::chrono::year_month_day start_from, int how_many_previous,
                                                         UseAdjusted use_adjusted,
                                                         const US_MarketHolidays* holidays) override;
    PF_Data ExtractStreamedData(const std::string& buffer) override;

    void StartStreaming() override;
    void StopStreaming() override;

    Mexc& operator=(const Mexc&) = delete;
    Mexc& operator=(Mexc&&) = delete;
};

#endif
