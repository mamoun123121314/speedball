#include "view/pixel_text.hpp"
#include <array>

namespace speedball {

std::string_view pixel_glyph(char c)
{
    constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    constexpr std::array<std::string_view, 26> pixels{
        "25755", "65656", "34443", "65556", "74647", "74644", "34553", "55755", "72227",
        "11152", "55655", "44447", "57755", "57775", "25552", "65644", "25573", "65655",
        "34216", "72222", "55557", "55552", "55575", "55255", "55222", "71247"};
    constexpr std::array<std::string_view, 26> lowercase{
        "00357", "44656", "00343", "11353", "02743", "23622", "03516", "44655", "20222",
        "10152", "44565", "62223", "00775", "00655", "00252", "06564", "03531", "00644",
        "00326", "27623", "00553", "00552", "00577", "00525", "00516", "00727"};
    if (const auto i = alphabet.find(c); i != std::string_view::npos) return pixels[i];
    if (c >= 'a' && c <= 'z') return lowercase[c-'a'];
    switch (c) {
    case '[': return "64446";
    case ']': return "31113";
    case '?': return "61202";
    case '!': return "22202";
    case '\'': return "22000";
    case '&': return "25253";
    case ',': return "00024";
    case '.': return "00002";
    case ':': return "02020";
    case '/': return "11244";
    case '-': return "00700";
    case '<': return "12421";
    case '>': return "42124";
    case '0': return "75557";
    case '5': return "74617";
    case '6': return "74657";
    case '7': return "71122";
    case '8': return "75757";
    case '9': return "75717";
    case '1': return "26227";
    case '2': return "61247";
    case '3': return "61216";
    case '4': return "55711";
    default: return {};
    }
}

}
