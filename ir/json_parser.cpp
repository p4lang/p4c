// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "ir/json_parser.h"

#include <cctype>
#include <iostream>
#include <list>
#include <utility>

#include "absl/strings/escaping.h"

namespace P4 {

// Hack to make << operator work multi-threaded
static thread_local int level = 0;

std::string getIndent(int l) {
    std::stringstream ss;
    for (int i = 0; i < l * 4; i++) ss << " ";
    return ss.str();
}

std::ostream &operator<<(std::ostream &out, const JsonData *json) {
    if (auto *obj = json->to<JsonObject>()) {
        out << "{";
        if (obj->size() > 0) {
            level++;
            out << std::endl;
            for (auto &e : *obj)
                out << getIndent(level) << e.first << " : " << e.second.get() << "," << std::endl;
            out << getIndent(--level);
        }
        out << "}";
    } else if (auto *vec = json->to<JsonVector>()) {
        out << "[";
        if (vec->size() > 0) {
            level++;
            out << std::endl;
            for (auto &e : *vec) {
                out << getIndent(level) << e.get() << "," << std::endl;
            }
            out << getIndent(--level);
        }
        out << "]";
    } else if (auto *s = json->to<JsonString>()) {
        out << "\"" << cstring(*s).escapeJson() << "\"";

    } else if (auto *num = json->to<JsonNumber>()) {
        out << num->val;

    } else if (auto *b = json->to<JsonBoolean>()) {
        out << (b->val ? "true" : "false");
    } else if (json->is<JsonNull>()) {
        out << "null";
    }
    return out;
}

void dump(const JsonData *json) { std::cout << json << std::endl; }

bool JsonData::strict = false;

static inline std::streamoff lastpos(std::istream &in) {
    // Query the buffer directly: tellg's sentry can set failbit at EOF and
    // throw before we can restore the state when stream exceptions are enabled.
    if (!in.rdbuf()) return -1;
    std::streamoff pos = in.rdbuf()->pubseekoff(0, std::ios::cur, std::ios::in);
    if (pos > 0) --pos;
    return pos;
}

static std::string token(std::istream &in) {
    std::string rv;
    while (in && !in.eof()) {
        auto ch = in.peek();
        if (ch == std::char_traits<char>::eof() ||
            (!isalnum(static_cast<unsigned char>(ch)) && ch != '_'))
            break;
        rv += static_cast<char>(in.get());
    }
    return rv;
}

// Strict input needs JSON escape and UTF-8 validation. CUnescape accepts C-only
// escapes but rejects JSON's escaped slash and UTF-16 surrogate pairs, which we
// normalize here. Legacy input goes directly to CUnescape.
static std::string jsonStringEscapes(std::string_view raw, std::streamoff position) {
    std::string result;
    auto invalid = [&]() { throw JsonData::error("invalid JSON string escape", position); };
    auto invalidUtf8 = [&]() { throw JsonData::error("invalid UTF-8 in JSON string", position); };
    auto hex4 = [&](size_t offset) {
        unsigned value = 0;
        if (offset + 4 > raw.size()) invalid();
        for (size_t i = offset; i < offset + 4; ++i) {
            char c = raw[i];
            unsigned digit = c >= '0' && c <= '9'   ? c - '0'
                             : c >= 'a' && c <= 'f' ? c - 'a' + 10
                             : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                                    : 16;
            if (digit == 16) invalid();
            value = value * 16 + digit;
        }
        return value;
    };
    for (size_t i = 0; i < raw.size(); ++i) {
        if (static_cast<unsigned char>(raw[i]) < 0x20) invalid();
        if (raw[i] != '\\') {
            auto lead = static_cast<unsigned char>(raw[i]);
            if (lead < 0x80) {
                result += raw[i];
                continue;
            }
            // Check raw UTF-8 as well as escaped Unicode scalar values.
            size_t length = lead >= 0xc2 && lead <= 0xdf   ? 2
                            : lead >= 0xe0 && lead <= 0xef ? 3
                            : lead >= 0xf0 && lead <= 0xf4 ? 4
                                                           : 0;
            if (!length || raw.size() - i < length) invalidUtf8();
            unsigned codepoint = lead & (0x7f >> length);
            for (size_t j = 1; j < length; ++j) {
                auto byte = static_cast<unsigned char>(raw[i + j]);
                if ((byte & 0xc0) != 0x80) invalidUtf8();
                codepoint = (codepoint << 6) | (byte & 0x3f);
            }
            if ((length == 3 && codepoint < 0x800) || (length == 4 && codepoint < 0x10000) ||
                (codepoint >= 0xd800 && codepoint <= 0xdfff) || codepoint > 0x10ffff)
                invalidUtf8();
            result.append(raw.substr(i, length));
            i += length - 1;
            continue;
        }
        if (++i == raw.size()) invalid();
        if (raw[i] == '/') {
            result += '/';
        } else if (raw[i] == 'u') {
            auto codepoint = hex4(i + 1);
            i += 4;
            if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
                if (i + 6 >= raw.size() || raw.substr(i + 1, 2) != "\\u") invalid();
                auto low = hex4(i + 3);
                if (low < 0xdc00 || low > 0xdfff) invalid();
                codepoint = 0x10000 + (codepoint - 0xd800) * 0x400 + low - 0xdc00;
                i += 6;
            } else if (codepoint >= 0xdc00 && codepoint <= 0xdfff) {
                invalid();
            }
            // CUnescape accepts a scalar through its eight-digit Unicode form.
            constexpr char hex[] = "0123456789abcdef";
            result += "\\U";
            for (int shift = 28; shift >= 0; shift -= 4) result += hex[(codepoint >> shift) & 15];
        } else {
            if (std::string_view("\"\\bfnrt").find(raw[i]) == std::string_view::npos) invalid();
            result += '\\';
            result += raw[i];
        }
    }
    return result;
}

// JSON permits only these four whitespace characters, independently of locale.
static std::istream &jsonCharacter(std::istream &in, char &ch, bool strict) {
    if (!strict) return in >> std::ws >> ch;
    while (in.good()) {
        auto ch = in.peek();
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') break;
        in.get();
    }
    return in.get(ch);
}

std::unique_ptr<JsonData> JsonData::parse(std::istream &in, bool strict) {
    std::unique_ptr<JsonData> json;
    if (strict && !in.good()) throw JsonData::error("unreadable JSON input", lastpos(in));
    while (in) {
        char ch = 0, tmp;
        jsonCharacter(in, ch, strict);
        std::streamoff start = lastpos(in);
        switch (ch & 0xff) {
            case '{': {
                string_map<std::unique_ptr<JsonData>> obj;
                do {
                    jsonCharacter(in, ch, strict);
                    if (ch == '}') {
                        if (strict && !obj.empty())
                            throw JsonData::error("extra ',' at end of object", lastpos(in));
                        break;
                    }
                    in.unget();

                    auto key = parse(in, strict);
                    jsonCharacter(in, ch, strict);
                    if (strict && (!in || ch != ':'))
                        throw JsonData::error("missing ':' in object", lastpos(in));
                    auto val = parse(in, strict);
                    if (strict && (!key || !key->is<JsonString>() || !val))
                        throw JsonData::error("invalid object member", lastpos(in));
                    if (strict && key->to<JsonString>()->find('\0') != std::string::npos)
                        throw JsonData::error("NUL in JSON object key is unsupported", lastpos(in));
                    obj[key->as<JsonString>()] = std::move(val);

                    jsonCharacter(in, ch, strict);
                    if (strict && (!in || (ch != ',' && ch != '}')))
                        throw JsonData::error("missing ',' in object", lastpos(in));
                } while (in && ch != '}');

                json = std::make_unique<JsonObject>(std::move(obj));
                json->start = start;
                json->finish = lastpos(in);
                return json;
            }
            case '[': {
                std::vector<std::unique_ptr<JsonData>> vec;
                do {
                    jsonCharacter(in, ch, strict);
                    if (ch == ']') {
                        if (strict && !vec.empty())
                            throw JsonData::error("extra ',' at end of vector", lastpos(in));
                        break;
                    }
                    in.unget();

                    auto elem = parse(in, strict);
                    vec.emplace_back(std::move(elem));

                    jsonCharacter(in, ch, strict);
                    if (strict && (!in || (ch != ',' && ch != ']')))
                        throw JsonData::error("missing ',' in vector", lastpos(in));
                } while (in && ch != ']');

                json = std::make_unique<JsonVector>(std::move(vec));
                json->start = start;
                json->finish = lastpos(in);
                return json;
            }
            case '"': {
                std::string s;
                getline(in, s, '"');
                while (!s.empty() && s.back() == '\\') {
                    int bscount = 0;  // odd number of '\' chars mean the quote is escaped
                    for (auto t = s.rbegin(); t != s.rend() && *t == '\\'; ++t) bscount++;
                    if ((bscount & 1) == 0) break;
                    s += '"';
                    std::string more;
                    getline(in, more, '"');
                    s += more;
                }
                if (strict && (!in || in.eof()))
                    throw JsonData::error("unterminated string", start);
                if (strict) s = jsonStringEscapes(s, start);
                if (!absl::CUnescape(s, &s) && strict)
                    throw JsonData::error("invalid string escape", start);
                json = std::make_unique<JsonString>(s);
                json->start = start;
                json->finish = lastpos(in);
                return json;
            }
            case '-':
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9': {
                // operator>>(istream, big_int) is broken and throws exceptions if the
                // number is not followed by whitespace, so we need to manually extract all
                // the digits into a buffer and convert that to big_int
                std::string num;
                if (strict) {
                    num += ch;
                    while (in && std::isdigit(in.peek())) num += static_cast<char>(in.get());
                    auto digits = std::string_view(num);
                    if (digits.starts_with('-')) digits.remove_prefix(1);
                    auto next = in.eof() ? std::char_traits<char>::eof() : in.peek();
                    bool delimiter = next == std::char_traits<char>::eof() || next == ',' ||
                                     next == ']' || next == '}' || next == ' ' || next == '\t' ||
                                     next == '\r' || next == '\n';
                    if (digits.empty() || (digits.size() > 1 && digits.front() == '0') ||
                        !delimiter)
                        throw JsonData::error("invalid JSON integer", start);
                } else {
                    do {
                        num += ch;
                        in >> ch;
                    } while (in && isdigit(static_cast<unsigned char>(ch)));
                    if (in)
                        in.unget();
                    else if (in.eof() && !in.bad())
                        in.clear(in.rdstate() & ~std::ios::failbit);
                }
                json = std::make_unique<JsonNumber>(big_int(num));
                json->start = start;
                json->finish = lastpos(in);
                return json;
            }
            case 't':
            case 'T':
                if (strict) {
                    auto tok = token(in);
                    if (ch != 't' || tok != "rue") {
                        tok = "Unexpected token " + (ch + tok);
                        throw JsonData::error(tok, start);
                    }
                } else {
                    in.ignore(3);
                }
                json = std::make_unique<JsonBoolean>(true);
                json->start = start;
                json->finish = lastpos(in);
                return json;
            case 'f':
            case 'F':
                if (strict) {
                    auto tok = token(in);
                    if (ch != 'f' || tok != "alse") {
                        tok = "Unexpected token " + (ch + tok);
                        throw JsonData::error(tok, start);
                    }
                } else {
                    in.ignore(4);
                }
                json = std::make_unique<JsonBoolean>(false);
                json->start = start;
                json->finish = lastpos(in);
                return json;
            case 'n':
            case 'N':
                if (strict) {
                    auto tok = token(in);
                    if (ch != 'n' || tok != "ull") {
                        tok = "Unexpected token " + (ch + tok);
                        throw JsonData::error(tok, start);
                    }
                } else {
                    in.ignore(3);
                }
                json = std::make_unique<JsonNull>();
                json->start = start;
                json->finish = lastpos(in);
            case 0xc2:
                in >> ch;
                if ((ch & 0xff) == 0xa0) continue;  // UTF-8 NBSP
                in.unget();
                goto failure;
            case 0xe2:
                in >> tmp;
                if ((tmp & 0xff) == 0x80) {
                    in >> tmp;
                    if ((tmp & 0xff) == 0x80 || (tmp & 0xff) == 0x81 || (tmp & 0xff) == 0x82 ||
                        (tmp & 0xff) == 0x83 || (tmp & 0xff) == 0x87 || (tmp & 0xff) == 0x88 ||
                        (tmp & 0xff) == 0x89 || (tmp & 0xff) == 0x8a || (tmp & 0xff) == 0xaf)
                        continue;  // various UTF-8 spaces
                    in.unget();
                } else if ((tmp & 0xff) == 0x81) {
                    in >> tmp;
                    if ((tmp & 0xff) == 0xa0) continue;  // UTF-8 word joiner
                    in.unget();
                }
                in.unget();
                goto failure;
            case 0xe3:
                in >> tmp;
                if ((tmp & 0xff) == 0x80) {
                    in >> tmp;
                    if ((tmp & 0xff) == 0x80) continue;  // ideographic space
                    in.unget();
                }
                in.unget();
                goto failure;
            case 0xef:
                in >> tmp;
                if ((tmp & 0xff) == 0xbb) {
                    in >> tmp;
                    if ((tmp & 0xff) == 0xbf) continue;  // BOM
                    in.unget();
                }
                in.unget();
                goto failure;
            default:
            failure:
                if (strict) {
                    if (isalpha(static_cast<unsigned char>(ch)) || ch == '_') {
                        auto tok = token(in);
                        tok = "Unexpected token " + (ch + tok);
                        throw JsonData::error(tok, start);
                    } else {
                        std::string msg = "Unexpected character '";
                        msg += ch;
                        while ((ch & 0xc0) == 0xc0) {
                            in >> tmp;
                            if ((tmp & 0xc0) != 0x80) {
                                in.unget();
                                break;
                            }
                            msg += tmp;
                            ch <<= 1;
                        }
                        msg += '\'';
                        throw JsonData::error(msg, start);
                    }
                }
                if (in && !isspace(static_cast<unsigned char>(ch))) in.unget();
                return json;
        }
    }
    return json;
}

std::istream &operator>>(std::istream &in, std::unique_ptr<JsonData> &json) {
    if (auto parsed = JsonData::parse(in, JsonData::strict)) json = std::move(parsed);
    return in;
}

std::pair<int, int> JsonData::LocationInfo::loc(std::streamoff l) {
    if (l < 0) return std::make_pair(-1, -1);
    auto it = line.upper_bound(l);
    --it;
    if (l > scanned) {
        in.clear();
        auto current = in.tellg();
        in.seekg(scanned);
        while (in && in.tellg() <= l) {
            if (in.get() == '\n') it = line.emplace_hint(line.end(), in.tellg(), it->second + 1);
        }
        scanned = in.tellg();
        in.seekg(current);
    }
    return std::make_pair(it->second, l - it->first + 1);
}

std::string JsonData::LocationInfo::desc(std::streamoff l) {
    if (l < 0) return "";
    auto lc = loc(l);
    return name + " line " + std::to_string(lc.first) + " col " + std::to_string(lc.second) + ":";
}

std::string JsonData::LocationInfo::desc(const JsonData &d) {
    if (d.finish < 0 || d.finish == d.start) return desc(d.start);
    if (d.start < 0) return desc(d.finish);
    auto s = loc(d.start), e = loc(d.finish);
    if (s.first != e.first)
        return name + " lines " + std::to_string(s.first) + " to " + std::to_string(e.first) + ":";
    return name + " line " + std::to_string(s.first) + " cols " + std::to_string(s.second) +
           " to " + std::to_string(e.second) + ":";
}

std::string JsonData::LocationInfo::desc(const JsonData::error &e) {
    if (e.data) return desc(*e.data);
    return desc(e.loc);
}

}  // namespace P4
