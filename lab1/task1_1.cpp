#include <iostream>
#include <string>

int main() {
    std::string s = "01234";
    for (std::size_t i = s.size(); i-- > 0; ) {
        std::cout << s[i] << std::endl;
    }
    return 0;
}
