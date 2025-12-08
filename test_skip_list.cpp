#include <gtest/gtest.h>
#include "SkipList.hpp" 

#include <vector>
#include <string>
#include <stdexcept>

using IntMap = skip_list<int, int>;

// Тест: конструктор по умолчанию
TEST(SkipListTest, DefaultConstruction) {
    IntMap sl;
    EXPECT_TRUE(sl.empty());
    EXPECT_EQ(sl.size(), 0u);
    EXPECT_EQ(sl.begin(), sl.end());
}

// Тест: вставка и поиск
TEST(SkipListTest, InsertAndFind) {
    IntMap sl;
    auto res = sl.insert({42, 100});
    EXPECT_TRUE(res.second);
    EXPECT_EQ(res.first->first, 42);
    EXPECT_EQ(res.first->second, 100);

    auto it = sl.find(42);
    ASSERT_NE(it, sl.end());
    EXPECT_EQ(it->first, 42);
    EXPECT_EQ(it->second, 100);

    EXPECT_EQ(sl.size(), 1u);
    EXPECT_FALSE(sl.empty());
}

// Тест: вставка дубликата
TEST(SkipListTest, InsertDuplicate) {
    IntMap sl;
    sl.insert({10, 1});
    auto res = sl.insert({10, 2}); // ключ уже есть
    EXPECT_FALSE(res.second);
    EXPECT_EQ(res.first->second, 1); // значение не изменилось
    EXPECT_EQ(sl.size(), 1u);
}

// Тест: operator[]
TEST(SkipListTest, SubscriptOperator) {
    IntMap sl;
    sl[5] = 50;
    EXPECT_EQ(sl.size(), 1u);
    EXPECT_EQ(sl[5], 50);

    sl[5] = 55;
    EXPECT_EQ(sl[5], 55);
}

// Тест: at()
TEST(SkipListTest, AtMethod) {
    IntMap sl;
    sl.insert({3, 30});

    EXPECT_EQ(sl.at(3), 30);
    EXPECT_THROW(sl.at(999), std::out_of_range);

    const IntMap& csl = sl;
    EXPECT_EQ(csl.at(3), 30);
    EXPECT_THROW(csl.at(999), std::out_of_range);
}

// Тест: erase по ключу
TEST(SkipListTest, EraseByKey) {
    IntMap sl;
    sl.insert({1, 10});
    sl.insert({2, 20});
    sl.insert({3, 30});

    EXPECT_EQ(sl.size(), 3u);
    EXPECT_EQ(sl.erase(2), 1u);
    EXPECT_EQ(sl.size(), 2u);
    EXPECT_EQ(sl.find(2), sl.end());

    EXPECT_EQ(sl.erase(999), 0u); // несуществующий ключ
}

// Тест: erase по итератору
TEST(SkipListTest, EraseByIterator) {
    IntMap sl;
    sl.insert({10, 100});
    sl.insert({20, 200});

    auto it = sl.find(10);
    ASSERT_NE(it, sl.end());
    sl.erase(it);
    EXPECT_EQ(sl.size(), 1u);
    EXPECT_EQ(sl.find(10), sl.end());
}

// Тест: итерация
TEST(SkipListTest, Iteration) {
    IntMap sl;
    sl.insert({3, 30});
    sl.insert({1, 10});
    sl.insert({2, 20});

    std::vector<int> keys;
    for (const auto& kv : sl) {
        keys.push_back(kv.first);
    }
    // Элементы должны быть в порядке возрастания ключей
    EXPECT_EQ(keys, (std::vector<int>{1, 2, 3}));
}

// Тест: begin/end
TEST(SkipListTest, BeginEnd) {
    IntMap sl;
    EXPECT_EQ(sl.begin(), sl.end());

    sl.insert({1, 1});
    EXPECT_NE(sl.begin(), sl.end());
    EXPECT_EQ(++sl.begin(), sl.end());
}

// Тест: clear
TEST(SkipListTest, Clear) {
    IntMap sl;
    sl.insert({1, 1});
    sl.insert({2, 2});
    sl.clear();
    EXPECT_TRUE(sl.empty());
    EXPECT_EQ(sl.size(), 0u);
    EXPECT_EQ(sl.begin(), sl.end());
}

// Тест: копирование
TEST(SkipListTest, CopyConstructorAndAssignment) {
    IntMap sl1;
    sl1[1] = 10;
    sl1[2] = 20;

    IntMap sl2(sl1);
    EXPECT_EQ(sl2.size(), 2u);
    EXPECT_EQ(sl2[1], 10);
    EXPECT_EQ(sl2[2], 20);

    IntMap sl3;
    sl3 = sl1;
    EXPECT_EQ(sl3.size(), 2u);
    EXPECT_EQ(sl3[1], 10);
    EXPECT_EQ(sl3[2], 20);
}

// Тест: swap
TEST(SkipListTest, Swap) {
    IntMap sl1, sl2;
    sl1[1] = 10;
    sl2[2] = 20;

    sl1.swap(sl2);
    EXPECT_EQ(sl1.size(), 1u);
    EXPECT_EQ(sl2.size(), 1u);
    EXPECT_EQ(sl1[2], 20);
    EXPECT_EQ(sl2[1], 10);
}

// Тест: операторы сравнения
TEST(SkipListTest, EqualityOperators) {
    IntMap a, b;
    a[1] = 10; a[2] = 20;
    b[1] = 10; b[2] = 20;
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);

    b[3] = 30;
    EXPECT_FALSE(a == b);
    EXPECT_TRUE(a != b);

    b.erase(3);
    b[2] = 25;
    EXPECT_FALSE(a == b);
}

// Тест: работа с нецелочисленными типами
TEST(SkipListTest, StringKey) {
    skip_list<std::string, int> sl;
    sl["apple"] = 5;
    sl["banana"] = 3;

    EXPECT_EQ(sl.size(), 2u);
    EXPECT_EQ(sl["apple"], 5);
    EXPECT_EQ(sl.find("banana")->second, 3);
}

// Тест: итератор после erase — безопасность
TEST(SkipListTest, IteratorAfterEraseIsSafe) {
    IntMap sl;
    sl[10] = 100;
    auto it = sl.find(10);
    ASSERT_NE(it, sl.end());

    sl.erase(it); // узел помечен как мёртвый

    // Попытка разыменования не валидированного итератора — исключение
    EXPECT_THROW((void)(*it), std::logic_error);
}

// Тест: erase диапазона
TEST(SkipListTest, EraseRange) {
    IntMap sl;
    sl[1] = 1;
    sl[2] = 2;
    sl[3] = 3;
    sl[4] = 4;

    auto first = sl.find(2);
    auto last = sl.find(4);
    sl.erase(first, last); // удаляем [2, 4) → удаляются 2 и 3

    EXPECT_EQ(sl.size(), 2u);
    EXPECT_NE(sl.find(1), sl.end());
    EXPECT_EQ(sl.find(2), sl.end());
    EXPECT_EQ(sl.find(3), sl.end());
    EXPECT_NE(sl.find(4), sl.end());
}
