#include "Text.h"

namespace {
bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
           c == '\v' || c == '\f';
}

// При вставке из текстовых редакторов встречаются U+00A0 и U+202F.
std::size_t spaceWidth(const std::string& text, std::size_t i) {
    if (isSpace(text[i])) return 1;
    if (text.compare(i, 2, "\xC2\xA0") == 0) return 2;
    if (text.compare(i, 3, "\xE2\x80\xAF") == 0) return 3;
    return 0;
}
}

std::string normalizeSpaces(const std::string& text) {
    std::string result;
    for (std::size_t i = 0; i < text.size();) {
        const std::size_t width = spaceWidth(text, i);
        if (width > 1) {
            result += ' ';
            i += width;
        } else {
            result += text[i++];
        }
    }
    return result;
}

std::string trim(const std::string& text) {
    // Оставляем внутренние пробелы комментария без изменений.
    std::size_t begin = text.size(), end = text.size();
    for (std::size_t i = 0; i < text.size();) {
        const std::size_t width = spaceWidth(text, i);
        if (width != 0) {
            i += width;
        } else {
            if (begin == text.size()) begin = i;
            end = ++i;
        }
    }
    return text.substr(begin, end - begin);
}

std::string collapseSpaces(const std::string& raw) {
    const std::string text = normalizeSpaces(raw);
    std::string result;
    bool pendingSpace = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (isSpace(c)) {
            pendingSpace = !result.empty();
            continue;
        }
        if (pendingSpace) {
            result += ' ';
            pendingSpace = false;
        }
        result += c;
    }
    return result;
}

std::size_t utf8Length(const std::string& text) {
    std::size_t length = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) != 0x80) {
            ++length;
        }
    }
    return length;
}

std::string fitWidth(const std::string& text, std::size_t width) {
    std::string result;
    std::size_t count = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) == 0x80) {
            result += text[i];
            continue;
        }
        if (count == width) {
            break;
        }
        result += text[i];
        ++count;
    }
    const std::size_t length = utf8Length(result);
    if (length < width) {
        result.append(width - length, ' ');
    }
    return result;
}
