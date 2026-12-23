#include "n_lorn/csv.hpp"

#include <cctype>
#include <stdexcept>

namespace nlorn {

std::string trim(std::string value) {
    std::size_t first = 0;
    while (first < value.size() &&
           std::isspace(static_cast<unsigned char>(value[first])) != 0) {
        ++first;
    }

    std::size_t last = value.size();
    while (last > first &&
           std::isspace(static_cast<unsigned char>(value[last - 1])) != 0) {
        --last;
    }

    return value.substr(first, last - first);
}

std::vector<std::string> parse_csv_record(const std::string& record) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    bool quote_closed = false;

    for (std::size_t index = 0; index < record.size(); ++index) {
        const char character = record[index];

        if (quoted) {
            if (character == '"') {
                if (index + 1 < record.size() && record[index + 1] == '"') {
                    field.push_back('"');
                    ++index;
                } else {
                    quoted = false;
                    quote_closed = true;
                }
            } else {
                field.push_back(character);
            }
            continue;
        }

        if (character == ',') {
            fields.push_back(trim(field));
            field.clear();
            quote_closed = false;
            continue;
        }

        if (character == '"') {
            if (!field.empty() || quote_closed) {
                throw std::invalid_argument("unexpected quote in CSV field");
            }
            quoted = true;
            continue;
        }

        if (quote_closed && std::isspace(static_cast<unsigned char>(character)) == 0) {
            throw std::invalid_argument("unexpected characters after quoted CSV field");
        }

        if (!quote_closed) {
            field.push_back(character);
        }
    }

    if (quoted) {
        throw std::invalid_argument("unterminated quoted CSV field");
    }

    fields.push_back(trim(field));
    return fields;
}

}  // namespace nlorn
