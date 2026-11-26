#include "Cli.h"

#include <iostream>

int main() {
    bank::Bank bank;
    bank::cli::Cli cli{bank, std::cin, std::cout};
    return cli.run();
}
