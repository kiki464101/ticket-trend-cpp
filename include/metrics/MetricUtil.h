#ifndef METRICUTIL_H
#define METRICUTIL_H

#include <algorithm>
#include <string>
#include <vector>

// 中位数（入参为副本，函数内排序）
inline double median(std::vector<double> values)
{
    if (values.empty())
        return 0.0;
    std::sort(values.begin(), values.end());
    const size_t n = values.size();
    if (n % 2 == 1)
        return values[n / 2];
    return (values[n / 2 - 1] + values[n / 2]) / 2.0;
}

// 按"字符数"截断（UTF-8 安全，避免切断多字节中文）
inline std::string utf8Truncate(const std::string& s, size_t maxChars)
{
    size_t chars = 0;
    size_t i = 0;
    while (i < s.size() && chars < maxChars) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        i += (c < 0x80) ? 1 : (c < 0xE0) ? 2 : (c < 0xF0) ? 3 : 4;
        ++chars;
    }
    if (i < s.size())
        return s.substr(0, i) + "…";
    return s;
}

#endif // METRICUTIL_H
