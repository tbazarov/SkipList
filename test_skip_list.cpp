// test_skip_list.cpp
#include "SkipList.hpp"
#include <gtest/gtest.h>
#include <map>
#include <vector>

// Тест: конструктор и empty/size
TEST(SkipListTest, EmptyAndSize) {
    skip_list<int, std::string> sl;
    EXPECT_TRUE(sl.empty());
    EXPECT_EQ(sl.size(), 0);

    sl.insert({1, "one"});
    EXPECT_FALSE(sl.empty());
    EXPECT_EQ(sl.size(), 1);
}

// Тест: вставка и поиск
TEST(SkipListTest, InsertAndFind) {
    skip_list<int, std::string> sl;
    auto res = sl.insert({42, "answer"});
    EXPECT_TRUE(res.second);
    EXPECT_EQ(res.first->first, 42);
    EXPECT_EQ(res.first->second, "answer");

    auto it = sl.find(42);
    EXPECT_NE(it, sl.end());
    EXPECT_EQ(it->second, "answer");

    EXPECT_EQ(sl.find(99), sl.end());
}

// Тест: operator[]
TEST(SkipListTest, SubscriptOperator) {
    skip_list<int, int> sl;
    sl[10] = 100;
    EXPECT_EQ(sl[10], 100);
    EXPECT_EQ(sl.size(), 1);

    sl[10] = 200;
    EXPECT_EQ(sl[10], 200); // значение изменилось
    EXPECT_EQ(sl.size(), 1); // размер не вырос
}

// Тест: at()
TEST(SkipListTest, AtMethod) {
    skip_list<int, std::string> sl;
    sl.insert({5, "five"});

    EXPECT_EQ(sl.at(5), "five");
    EXPECT_THROW(sl.at(99), std::out_of_range);

    const auto& csl = sl;
    EXPECT_EQ(csl.at(5), "five");
    EXPECT_THROW(csl.at(99), std::out_of_range);
}

// Тест: erase
TEST(SkipListTest, Erase) {
    skip_list<int, int> sl;
    sl.insert({1, 10});
    sl.insert({2, 20});
    sl.insert({3, 30});

    EXPECT_EQ(sl.size(), 3);
    EXPECT_EQ(sl.erase(2), 1);
    EXPECT_EQ(sl.size(), 2);
    EXPECT_EQ(sl.erase(99), 0); // не существует

    auto it = sl.find(1);
    sl.erase(it);
    EXPECT_EQ(sl.size(), 1);
    EXPECT_EQ(sl.find(1), sl.end());
}

// Тест: итерация
TEST(SkipListTest, Iteration) {
    skip_list<int, char> sl;
    sl.insert({3, 'c'});
    sl.insert({1, 'a'});
    sl.insert({2, 'b'});

    std::vector<std::pair<int, char>> expected = {{1, 'a'}, {2, 'b'}, {3, 'c'}};
    std::vector<std::pair<int, char>> actual;

    for (const auto& kv : sl) {
        actual.push_back(kv);
    }

    EXPECT_EQ(actual, expected);
}

// Тест: clear и swap
TEST(SkipListTest, ClearAndSwap) {
    skip_list<int, int> a, b;
    a.insert({1, 10});
    a.insert({2, 20});
    b.insert({3, 30});

    a.swap(b);
    EXPECT_EQ(a.size(), 1);
    EXPECT_EQ(b.size(), 2);
    EXPECT_EQ(a.find(3)->second, 30);
    EXPECT_EQ(b.find(1)->second, 10);

    a.clear();
    EXPECT_TRUE(a.empty());
}

// Тест: копирование
TEST(SkipListTest, CopyConstructorAndAssignment) {
    skip_list<std::string, int> original;
    original["alpha"] = 1;
    original["beta"] = 2;

    skip_list<std::string, int> copy(original);
    EXPECT_EQ(copy.size(), 2);
    EXPECT_EQ(copy["alpha"], 1);

    skip_list<std::string, int> assigned;
    assigned = original;
    EXPECT_EQ(assigned, original);
}

// Тест: сравнение
TEST(SkipListTest, Equality) {
    skip_list<int, int> a, b;
    a[1] = 10; a[2] = 20;
    b[1] = 10; b[2] = 20;
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);

    b[3] = 30;
    EXPECT_FALSE(a == b);
}