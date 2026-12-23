#ifndef N_LORN_CSV_HPP
#define N_LORN_CSV_HPP

#include <string>
#include <vector>

namespace nlorn {

std::string trim(std::string value);
std::vector<std::string> parse_csv_record(const std::string& record);

}  // namespace nlorn

#endif  // N_LORN_CSV_HPP
