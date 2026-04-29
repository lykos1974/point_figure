#include "Mexc.h"

#include <json/json.h>

#include <algorithm>
#include <chrono>
#include <format>

using namespace std::string_literals;

Mexc::Mexc(const Host& host, const Port& port, const APIKey& api_key, const Prefix& prefix)
    : RemoteDataSource(host, port, api_key, prefix)
{
}

RemoteDataSource::TopOfBookList Mexc::GetTopOfBookAndLastClose()
{
    throw std::runtime_error("Mexc::GetTopOfBookAndLastClose is not implemented.");
}

std::vector<StockDataRecord> Mexc::GetMostRecentTickerData(const std::string&, std::chrono::year_month_day, int,
                                                           UseAdjusted, const US_MarketHolidays*)
{
    throw std::runtime_error("Mexc::GetMostRecentTickerData is not implemented.");
}

void Mexc::StartStreaming()
{
    Json::Value req;
    req["method"] = "SUBSCRIPTION";
    Json::Value params{Json::arrayValue};
    for (auto symbol : symbol_list)
    {
        std::ranges::transform(symbol, symbol.begin(), [](unsigned char c) { return std::toupper(c); });
        params.append(std::format("spot@public.deals.v3.api@{}", symbol));
    }
    req["params"] = params;
    ws.write(net::buffer(req.toStyledString()));
}

void Mexc::StopStreaming()
{
    Json::Value req;
    req["method"] = "UNSUBSCRIPTION";
    Json::Value params{Json::arrayValue};
    for (auto symbol : symbol_list)
    {
        std::ranges::transform(symbol, symbol.begin(), [](unsigned char c) { return std::toupper(c); });
        params.append(std::format("spot@public.deals.v3.api@{}", symbol));
    }
    req["params"] = params;
    ws.write(net::buffer(req.toStyledString()));
}

RemoteDataSource::PF_Data Mexc::ExtractStreamedData(const std::string& buffer)
{
    PF_Data result;
    Json::Value root;
    Json::CharReaderBuilder b;
    std::string errs;
    std::istringstream s{buffer};
    if (!parseFromStream(b, s, &root, &errs))
    {
        throw std::runtime_error("Problem parsing Mexc response: "s + errs);
    }

    if (root.isMember("code") && root["code"].asInt() != 0)
    {
        return result;
    }

    if (!root.isMember("c") || !root.isMember("d") || !root["d"].isMember("deals"))
    {
        return result;
    }

    auto channel = root["c"].asString();
    auto p = channel.rfind('@');
    if (p == std::string::npos)
    {
        return result;
    }
    result.ticker_ = channel.substr(p + 1);

    const auto& deals = root["d"]["deals"];
    if (deals.empty())
    {
        return result;
    }

    const auto& last = deals[deals.size() - 1];
    if (!last.isMember("p") || !last.isMember("v") || !last.isMember("t"))
    {
        return result;
    }

    result.last_price_ = decimal::Decimal{last["p"].asString()};
    result.last_size_ = std::max(1, last["v"].asInt());
    auto t_ms = std::chrono::milliseconds{last["t"].asInt64()};
    result.time_stamp_nanoseconds_utc_ = UTC_TmPt_NanoSecs{std::chrono::duration_cast<std::chrono::nanoseconds>(t_ms)};
    result.market_status_ = EodMktStatus::e_open;

    return result;
}
