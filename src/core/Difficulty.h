#pragma once

struct Difficulty {
    int cols = 9;
    int rows = 9;
    int mines = 10;

    static Difficulty beginner();
    static Difficulty intermediate();
    static Difficulty expert();

    bool isValid() const;
    bool operator==(const Difficulty&) const = default;
};
