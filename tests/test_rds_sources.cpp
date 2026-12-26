// NEXUSWAVE-NODE-RDS - the RadioText sources: parsers, filters, template and turns, with a stand-in for the network.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <mutex>
#include <string>

#include "../core/rds_sources.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using namespace nexuswave;

struct MemorySourceStore : RdsSourceStore {
    std::string text;
    bool load(std::string& out) override {
        out = text;
        return !text.empty();
    }
    bool save(const std::string& value) override {
        text = value;
        return true;
    }
};

struct FakeFetcher : RdsSourceFetcher {
    std::string answer;
    std::string error;
    std::string request;
    int calls = 0;
    std::string exchange(const RdsEndpoint&, const std::string& sent, std::size_t maximum,
                         const std::function<bool(const std::string&)>&, std::string& got) override {
        ++calls;
        request = sent;
        got = answer.substr(0, maximum);
        return error;
    }
    std::string read_file(const std::string&, std::size_t, std::string& got) override {
        ++calls;
        got = answer;
        return error;
    }
};

static std::string http(const std::string& body) { return "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n\r\n" + body; }

static std::string stream(const std::string& metadata) {
    std::string block = metadata;
    block.resize((block.size() + 15) / 16 * 16, '\0');
    return "ICY 200 OK\r\nicy-metaint:8\r\n\r\nAUDIOAUD" + std::string(1, static_cast<char>(block.size() / 16)) + block;
}

static void endpoints() {
    RdsEndpoint to;
    CHECK(rds_source_endpoint("192.168.1.20:8000/status.json", 80, to) && to.port == 8000 && to.path == "/status.json");
    CHECK(to.host == "192.168.1.20:8000" && to.address == 0xC0A80114U);
    CHECK(rds_source_endpoint("10.0.0.2", 80, to) && to.port == 80 && to.path == "/" && to.host == "10.0.0.2:80");
    for (const char* bad : {"8.8.8.8", "radio.example", "192.168.1.256", "192.168.1.1:0", "192.168.1.1:70000",
                            "192.168.1.1/a b", "192.168.1.1/a\r\nHost: x", "192.168.1.1@8.8.8.8", "1.2.3"}) {
        CHECK(!rds_source_endpoint(bad, 80, to));
    }
    CHECK(rds_source_address_ok("http", "http://127.0.0.1/x", to));
    CHECK(!rds_source_address_ok("http", "https://127.0.0.1/x", to));
    CHECK(rds_source_address_ok("tcp", "172.16.0.9:4000", to));
    CHECK(!rds_source_address_ok("tcp", "172.16.0.9", to));
    CHECK(rds_source_address_ok("file", "onair.txt", to));
    CHECK(!rds_source_address_ok("file", "../secret", to) && !rds_source_address_ok("file", "/etc/passwd", to));
}

static void parsers() {
    RdsSourceValue value;
    CHECK(rds_source_body("{\"artist\":\"Ana\",\"title\":\"Sol\"}", "", value) && value.artist == "Ana" && value.title == "Sol");
    CHECK(rds_source_body("{\"now\":{\"song\":\"Ana - Sol\"}}", "now.song", value) && value.artist == "Ana" && value.title == "Sol");
    CHECK(!rds_source_body("{\"now\":1}", "now.song", value));
    CHECK(!rds_source_body("{broken", "", value));
    CHECK(!rds_source_body("<xml/>", "", value));
    CHECK(rds_source_body("\xEF\xBB\xBF  Ana - Sol\nsecond line\n", "", value) && value.artist == "Ana" && value.title == "Sol");
    CHECK(rds_source_body("   ", "", value) && value.empty());

    std::string body;
    CHECK(rds_source_http(http("x"), body).empty() && body == "x");
    CHECK(rds_source_http("HTTP/1.1 302 Found\r\nLocation: http://8.8.8.8/\r\n\r\n", body) == "not_ok");
    CHECK(rds_source_http("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n1\r\nx", body) == "chunked");
    CHECK(rds_source_http("rubbish", body) == "bad_answer");

    std::string title;
    CHECK(rds_source_icy(stream("StreamTitle='Ana - Sol';"), title) == RdsIcy::kTitle && title == "Ana - Sol");
    CHECK(rds_source_icy(stream("StreamTitle='Ana - Sol';").substr(0, 40), title) == RdsIcy::kMore);
    CHECK(rds_source_icy(stream(""), title) == RdsIcy::kNoChange);
    CHECK(rds_source_icy("ICY 200 OK\r\nicy-metaint:999999\r\n\r\n", title) == RdsIcy::kBad);
    CHECK(rds_source_icy("HTTP/\r\n\r\n", title) == RdsIcy::kBad);
    CHECK(rds_source_icy("HTTP/1.0 404 Not Found\r\nicy-metaint:8\r\n\r\n", title) == RdsIcy::kBad);

    // Latin-1 from an old stream, control characters and typographic signs.
    CHECK(rds_source_clean("Canci\xF3n") == "Canci\xC3\xB3n");
    CHECK(rds_source_clean("a\x01\r\n  b\xE2\x80\x99s \xE2\x80\x93 c\xE2\x80\xA6") == "a b's - c...");
}

static void filters_and_pattern() {
    RdsSourceConfig config;
    CHECK(rds_source_set(config, "block", "advert,promo").empty());
    CHECK(rds_source_set(config, "remove", "[HQ],official video").empty());
    CHECK(rds_source_set(config, "replace", "&=>and").empty());
    CHECK(rds_source_set(config, "strip_brackets", "1").empty());
    CHECK(rds_source_set(config, "case", "title").empty());
    RdsSourceValue value{"ANA & LUZ", "EL SOL (radio edit) official video", ""};
    CHECK(rds_source_filter(config, value) && value.artist == "Ana And Luz");
    CHECK(value.title == "El Sol");  // the words to remove are matched as written, before the case is changed
    value = {"", "Big ADVERT now", ""};
    CHECK(!rds_source_filter(config, value));
    CHECK(rds_source_set(config, "min_chars", "10").empty());
    value = {"", "Short", ""};
    CHECK(!rds_source_filter(config, value));
    CHECK(rds_source_set(config, "case", "upper").empty());
    value = {"", "canci\xC3\xB3n del d\xC3\xAD" "a", ""};
    CHECK(rds_source_filter(config, value) && value.title == "CANCI\xC3\x93N DEL D\xC3\x8D" "A");

    const RdsSourceValue song{"Ana", "Sol", ""};
    const std::uint64_t christmas_eve = 1798103100;  // Thursday 24/12/2026 09:05
    CHECK(rds_source_fill("{title} by {artist} on {name}", song, "NEXUS", "en", std::nullopt) == "Sol by Ana on NEXUS");
    CHECK(rds_source_fill("{weekday} {daymonth} {time}", song, "", "es", christmas_eve) == "JUEVES 24 DIC 09:05");
    CHECK(rds_source_fill("{wd} {date}", song, "", "de", christmas_eve) == "DO 24/12/2026");
    CHECK(rds_source_fill("{weekday}", song, "", "pl", christmas_eve) == "CZWARTEK");
    CHECK(rds_source_fill("{time} {title}", song, "", "en", std::nullopt).empty());  // the time is not known
    CHECK(rds_source_fill("Now: {artist} - {title}", RdsSourceValue{}, "", "en", std::nullopt).empty());
    CHECK(rds_source_fill("{artist} - {title}", {"", "Sol", ""}, "", "en", std::nullopt) == "Sol");
    CHECK(rds_source_fill("{text} {other}", {"Ana", "Sol", ""}, "", "en", std::nullopt) == "Ana - Sol {other}");

    RdsSourceConfig plain;
    CHECK(rds_source_compose(plain, song, "", std::nullopt) == "Ana\tSol");
    CHECK(rds_source_compose(plain, {"", "", "News"}, "", std::nullopt) == "\tNews");
    CHECK(rds_source_compose(plain, {}, "", std::nullopt).empty());

    // Every language has its whole names.
    for (const RdsDayNames& names : kRdsDayNames) {
        for (const char* one : names.days) CHECK(*one != '\0');
        for (const char* one : names.brief) CHECK(*one != '\0');
        for (const char* one : names.months) CHECK(*one != '\0');
        std::string codes;
        for (const char* one : names.days) CHECK(rds_encode_text(one, codes));
        for (const char* one : names.months) CHECK(rds_encode_text(one, codes));
    }
}

static void configuration() {
    RdsSourceConfig config;
    CHECK(config.type == "off" && config.every_s == 15 && config.hold_s == 120);
    CHECK(rds_source_set(config, "type", "ftp") == "type_invalid");
    CHECK(rds_source_set(config, "address", "http://8.8.8.8/") == "address_invalid");
    CHECK(rds_source_set(config, "every_s", "1") == "every_s_invalid");
    CHECK(rds_source_set(config, "hold_s", "9999") == "hold_s_invalid");
    CHECK(rds_source_set(config, "language", "xx") == "language_invalid");
    CHECK(rds_source_set(config, "block", "a,b,c,d,e,f,g,h,i") == "too_many");
    CHECK(rds_source_set(config, "replace", "nothing") == "replace_invalid");
    CHECK(rds_source_set(config, "template", "a\nb") == "invalid_value");
    CHECK(rds_source_set(config, "colour", "red") == "unknown_key");
    CHECK(rds_source_set(config, "type", "icy").empty() && rds_source_set(config, "address", "http://10.0.0.5:8000/live").empty());
    CHECK(rds_source_set(config, "replace", "a=>b").empty() && rds_source_set(config, "template", "{title}").empty());
    const RdsSourceConfig back = rds_source_read(rds_source_write(config));
    CHECK(back.type == "icy" && back.address == config.address && back.pattern == "{title}" && back.replace.size() == 1);
    CHECK(rds_source_read("type=icy\nnot a line\n").type == "off");
}

static void turns() {
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsLive live(scheduler);
    std::mutex guard;
    MemorySourceStore store;
    FakeFetcher fetcher;
    RdsSources sources(live, guard, store, fetcher);
    const std::string station = "nexuswave-rds=1\npi=E2C1\nps=NEXUS FM\nradiotext=Station text\n";
    std::string answer;
    const auto set = [&](const std::string& words) {
        CHECK(sources.command("src set " + words, answer));
        CHECK(answer.rfind("kept", 0) == 0);
    };

    // Off from the factory: nothing is read.
    CHECK(live.apply(rds_parse(station + "now_playing=1\n").config).empty());
    sources.poll(0, std::nullopt);
    CHECK(fetcher.calls == 0 && sources.current_state() == "off");

    set("type http");
    set("address http://192.168.1.20/now");
    // The station has to take "now playing" too; otherwise nothing is read.
    CHECK(live.apply(rds_parse(station).config).empty());
    sources.poll(1, std::nullopt);
    CHECK(fetcher.calls == 0 && sources.current_state() == "now_playing_off");

    CHECK(live.apply(rds_parse(station + "now_playing=1\n").config).empty());
    fetcher.answer = http("Ana - Sol");
    sources.poll(20, std::nullopt);
    CHECK(sources.current_state() == "ok" && scheduler.config().radio_text == "Ana - Sol");
    CHECK(fetcher.request.rfind("GET /now HTTP/1.0\r\nHost: 192.168.1.20:80\r\n", 0) == 0);
    sources.poll(25, std::nullopt);
    CHECK(fetcher.calls == 1);  // not before its turn

    // New settings drop the item; the next turn gives it again.
    CHECK(live.apply(rds_parse(station + "now_playing=1\n").config).empty());
    CHECK(scheduler.config().radio_text == "Station text");
    sources.poll(36, std::nullopt);
    CHECK(scheduler.config().radio_text == "Ana - Sol");

    // A failure keeps the text for hold_s seconds, then takes it away.
    fetcher.error = "no_connection";
    fetcher.answer.clear();
    sources.poll(60, std::nullopt);
    CHECK(sources.current_state() == "no_connection" && scheduler.config().radio_text == "Ana - Sol");
    sources.poll(200, std::nullopt);
    CHECK(scheduler.config().radio_text == "Station text");

    fetcher.error.clear();
    fetcher.answer = http("Ana - Sol");
    sources.poll(220, std::nullopt);
    CHECK(scheduler.config().radio_text == "Ana - Sol");
    set("block sol");
    sources.poll(221, std::nullopt);
    CHECK(sources.current_state() == "nothing" && scheduler.config().radio_text == "Station text");

    set("block");
    set("type icy");
    set("template On air: {title}");
    fetcher.answer = stream("StreamTitle='Ana - Luna';");
    sources.poll(240, std::nullopt);
    CHECK(scheduler.config().radio_text == "On air: Luna");
    CHECK(fetcher.request.find("Icy-MetaData: 1\r\n") != std::string::npos);
    fetcher.answer = stream("");
    sources.poll(260, std::nullopt);
    CHECK(scheduler.config().radio_text == "On air: Luna");

    set("template");
    set("type tcp");
    set("address 192.168.1.30:4000");
    fetcher.answer = "Luz\tMar\n";
    sources.poll(280, std::nullopt);
    CHECK(scheduler.config().radio_text == "Luz - Mar");

    set("type file");
    set("address onair.txt");
    fetcher.answer = "News at nine\n";
    sources.poll(300, std::nullopt);
    CHECK(scheduler.config().radio_text == "News at nine");

    // Turned off: what it had put goes away. The configuration is kept for the next start.
    set("type off");
    sources.poll(301, std::nullopt);
    CHECK(scheduler.config().radio_text == "Station text");
    RdsSources again(live, guard, store, fetcher);
    again.restore();
    CHECK(again.command("src", answer) && answer.find("address=onair.txt\n") != std::string::npos);
    CHECK(again.command("src help", answer) && answer.rfind("src | src test | src set", 0) == 0);
    CHECK(!again.command("sim", answer));
}

static void lists_of_json() {
    RdsSourceValue value;
    CHECK(rds_source_body("[{\"now\":{\"song\":\"Ana - Sol\"}}]", "0.now.song", value) && value.title == "Sol");
    CHECK(rds_source_body("{\"shows\":[{\"t\":\"A\"},{\"t\":\"B\"}]}", "shows.1.t", value) && value.title == "B");
    CHECK(!rds_source_body("{\"shows\":[{\"t\":\"A\"}]}", "shows.1.t", value));
    CHECK(!rds_source_body("{\"shows\":[{\"t\":\"A\"}]}", "shows.first.t", value));
    CHECK(!rds_source_body("[\"a\",\"b\"]", "", value));
    // A text that only begins with a bracket stays a text.
    CHECK(rds_source_body("[live] Ana - Sol\n", "", value) && value.artist == "[live] Ana" && value.title == "Sol");
}

static void capitals_beyond_latin_one() {
    RdsSourceConfig config;
    config.text_case = "upper";
    RdsSourceValue value;
    value.title = "\xc5\x99\xc3\xa1" "d \xc5\xbe \xc5\xb1 \xc3\xbf";  // řád ž ű ÿ
    CHECK(rds_source_filter(config, value));
    CHECK(value.title == "\xc5\x98\xc3\x81" "D \xc5\xbd \xc5\xb0 \xc5\xb8");  // ŘÁD Ž Ű Ÿ
    config.text_case = "title";
    value.title = "\xc4\x8c" "ESK\xc3\x9d \xc4\xb9" "AS";  // ČESKÝ ĹAS
    CHECK(rds_source_filter(config, value) && value.title == "\xc4\x8c" "esk\xc3\xbd \xc4\xb9" "as");
    // A blocked word is found whatever its capitals.
    config.block = {"\xc5\x99\xc3\xa1" "d"};
    value.title = "\xc5\x98\xc3\x81" "D";
    CHECK(!rds_source_filter(config, value));
}

static void try_without_air() {
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsLive live(scheduler);
    std::mutex guard;
    MemorySourceStore store;
    FakeFetcher fetcher;
    RdsSources sources(live, guard, store, fetcher);
    std::string answer;
    CHECK(sources.command("src test", answer) && answer.rfind("the source is off", 0) == 0 && fetcher.calls == 0);
    // The station does not take "now playing": the source can be tried all the same and nothing changes on air.
    CHECK(live.apply(rds_parse("nexuswave-rds=1\npi=E2C1\nps=NEXUS FM\nradiotext=Station text\n").config).empty());
    CHECK(sources.command("src set type http", answer) && sources.command("src set address http://192.168.1.20/now", answer));
    fetcher.answer = http("Ana - Sol");
    CHECK(sources.command("src test", answer));
    CHECK(answer == "artist=Ana\ntitle=Sol\ntext=\nwould_show=Ana|Sol\nresult=ok");
    CHECK(scheduler.config().radio_text == "Station text");
    CHECK(sources.command("src set template {name}: {title}", answer) && sources.command("src test", answer));
    CHECK(answer.find("would_show=NEXUS FM: Sol\n") != std::string::npos);
    CHECK(sources.command("src set block ana", answer) && sources.command("src test", answer));
    CHECK(answer.find("result=filtered") != std::string::npos);
    fetcher.error = "no_connection";
    CHECK(sources.command("src test", answer) && answer == "result=no_connection");
}

int main() {
    endpoints();
    parsers();
    filters_and_pattern();
    configuration();
    turns();
    lists_of_json();
    capitals_beyond_latin_one();
    try_without_air();
    if (failures == 0) std::printf("OK\n");
    return failures == 0 ? 0 : 1;
}
