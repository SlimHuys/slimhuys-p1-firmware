#pragma once
/**
 * Begrensde ontvanger voor een HTTP-body.
 *
 * `HTTPClient::getString()` leest alles wat de server stuurt in het geheugen.
 * Een kapotte of kwaadaardige server (of iemand die het verkeer onderschept)
 * kan zo de heap van de ESP32 opblazen. Gebruik:
 *
 *   BoundedSink sink(4096);
 *   int rc = http.writeToStream(&sink);   // ontchunkt zelf
 *   if (rc < 0 || sink.overflowed()) { ... fout ... }
 *   String body = sink.str();
 *
 * Zodra de grens bereikt is, geeft write() 0 terug; writeToStream stopt dan
 * met een fout in plaats van verder te lezen.
 */
#include <Arduino.h>

class BoundedSink : public Stream {
public:
    explicit BoundedSink(size_t limit) : _limit(limit) { _buf.reserve(limit < 1024 ? limit : 1024); }

    size_t write(uint8_t c) override {
        if (_buf.length() >= _limit) { _overflow = true; return 0; }
        _buf += (char)c;
        return 1;
    }
    size_t write(const uint8_t* data, size_t size) override {
        if (_buf.length() + size > _limit) { _overflow = true; return 0; }
        _buf.concat((const char*)data, size);
        return size;
    }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
    void flush() override {}

    bool overflowed() const { return _overflow; }
    const String& str() const { return _buf; }

private:
    size_t _limit;
    String _buf;
    bool _overflow = false;
};
