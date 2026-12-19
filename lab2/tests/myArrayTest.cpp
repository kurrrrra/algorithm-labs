#include "../myArray.h"

#include <gtest/gtest.h>

#include <string>
#include <utility>

TEST(ArrayTest, StartsEmpty) {
    Array<int> array;
    EXPECT_EQ(array.size(), 0);
}

TEST(ArrayTest, InsertAtEndReturnsIndex) {
    Array<int> array;

    EXPECT_EQ(array.insert(10), 0);
    EXPECT_EQ(array.insert(20), 1);
    EXPECT_EQ(array.insert(30), 2);

    ASSERT_EQ(array.size(), 3);
    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 20);
    EXPECT_EQ(array[2], 30);
}

TEST(ArrayTest, InsertAtBeginningMiddleAndEnd) {
    Array<int> array;
    array.insert(10);
    array.insert(30);

    EXPECT_EQ(array.insert(0, 5), 0);
    EXPECT_EQ(array.insert(2, 20), 2);
    EXPECT_EQ(array.insert(array.size(), 40), 4);

    ASSERT_EQ(array.size(), 5);
    EXPECT_EQ(array[0], 5);
    EXPECT_EQ(array[1], 10);
    EXPECT_EQ(array[2], 20);
    EXPECT_EQ(array[3], 30);
    EXPECT_EQ(array[4], 40);
}

TEST(ArrayTest, StringsSurviveSeveralBufferGrowths) {
    Array<std::string> array(1);

    const std::string first(100, 'A');
    const std::string second(100, 'B');
    const std::string third(100, 'C');
    const std::string fourth(100, 'D');

    array.insert(first);  //capacity 1
    array.insert(second); //growth до 2
    array.insert(third);  //growth до 4
    array.insert(fourth);

    ASSERT_EQ(array.size(), 4);
    EXPECT_EQ(array[0], first);
    EXPECT_EQ(array[1], second);
    EXPECT_EQ(array[2], third);
    EXPECT_EQ(array[3], fourth);
}

TEST(ArrayTest, InsertValueFromSameArray) {
    Array<std::string> array(2);
    array.insert("zero");
    array.insert("one");
    array.insert("two"); //capacity growth

    array.insert(0, array[2]);

    ASSERT_EQ(array.size(), 4);
    EXPECT_EQ(array[0], "two");
    EXPECT_EQ(array[1], "zero");
    EXPECT_EQ(array[2], "one");
    EXPECT_EQ(array[3], "two");
}

TEST(ArrayTest, RemoveFromBeginningMiddleAndEnd) {
    Array<int> array;
    for (int value = 1; value <= 5; ++value) {
        array.insert(value);
    }

    array.remove(0);
    ASSERT_EQ(array.size(), 4);
    EXPECT_EQ(array[0], 2);
    EXPECT_EQ(array[3], 5);

    array.remove(1);
    ASSERT_EQ(array.size(), 3);
    EXPECT_EQ(array[0], 2);
    EXPECT_EQ(array[1], 4);
    EXPECT_EQ(array[2], 5);

    array.remove(2);
    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(array[0], 2);
    EXPECT_EQ(array[1], 4);
}

TEST(ArrayTest, RemoveKeepsTheSameBuffer) {
    Array<std::string> array;
    array.insert("first");
    array.insert("second");
    array.insert("third");
    const auto* buffer = &array[0];

    array.remove(1);

    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(&array[0], buffer);
    EXPECT_EQ(array[0], "first");
    EXPECT_EQ(array[1], "third");
}

TEST(ArrayTest, CopyCreatesIndependentArray) {
    Array<std::string> original;
    original.insert("one");
    original.insert("two");

    Array<std::string> copy(original);
    copy[0] = "changed";

    EXPECT_EQ(original[0], "one");
    EXPECT_EQ(original[1], "two");
    EXPECT_EQ(copy[0], "changed");
    EXPECT_EQ(copy[1], "two");
}

TEST(ArrayTest, MoveConstructorTransfersBuffer) {
    Array<std::string> source;
    source.insert("one");
    source.insert("two");

    Array<std::string> moved(std::move(source));

    EXPECT_EQ(source.size(), 0);
    ASSERT_EQ(moved.size(), 2);
    EXPECT_EQ(moved[0], "one");
    EXPECT_EQ(moved[1], "two");
    source.insert("reusable");
    EXPECT_EQ(source[0], "reusable");
}

TEST(ArrayTest, CopyAssignmentIsIndependent) {
    Array<std::string> source;
    source.insert("source");
    Array<std::string> destination;
    destination.insert("old");

    destination = source;
    destination[0] = "destination";

    EXPECT_EQ(source[0], "source");
    EXPECT_EQ(destination[0], "destination");
}

TEST(ArrayTest, MoveAssignmentTransfersValues) {
    Array<std::string> source;
    source.insert("one");
    source.insert("two");
    Array<std::string> destination;
    destination.insert("old");

    destination = std::move(source);

    EXPECT_EQ(source.size(), 0);
    ASSERT_EQ(destination.size(), 2);
    EXPECT_EQ(destination[0], "one");
    EXPECT_EQ(destination[1], "two");
}

TEST(ArrayTest, IteratorCanReadAndWrite) {
    Array<int> array;
    array.insert(1);
    array.insert(2);
    array.insert(3);

    auto iterator = array.iterator();
    iterator.set(iterator.get() * 10);
    iterator.next();
    iterator.set(iterator.get() * 10);

    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 20);
    EXPECT_EQ(array[2], 3);
}

TEST(ArrayTest, IteratorVisitsLastElement) {
    Array<int> array;
    array.insert(1);
    array.insert(2);
    array.insert(3);

    int sum = 0;
    auto iterator = array.iterator();
    while (true) {
        sum += iterator.get();
        if (!iterator.hasNext()) {
            break;
        }
        iterator.next();
    }

    EXPECT_EQ(sum, 6);
}

TEST(ArrayTest, ReverseIteratorVisitsAllElements) {
    Array<int> array;
    array.insert(1);
    array.insert(2);
    array.insert(3);

    int expected = 3;
    auto iterator = array.reverseIterator();
    while (true) {
        EXPECT_EQ(iterator.get(), expected--);
        if (!iterator.hasNext()) {
            break;
        }
        iterator.next();
    }

    EXPECT_EQ(expected, 0);
}

TEST(ArrayTest, ConstIteratorCannotModifyThroughType) {
    Array<int> array;
    array.insert(10);
    array.insert(20);
    const Array<int>& view = array;

    auto iterator = view.iterator();
    EXPECT_EQ(iterator.get(), 10);
    iterator.next();
    EXPECT_EQ(iterator.get(), 20);
}

TEST(ArrayTest, DereferenceAndIncrementOperatorsWork) {
    Array<int> array;
    array.insert(10);
    array.insert(20);
    array.insert(30);

    auto iterator = array.begin();
    EXPECT_EQ(*iterator, 10);
    EXPECT_EQ(*iterator++, 10);
    EXPECT_EQ(*iterator, 20);
    EXPECT_EQ(*++iterator, 30);
    EXPECT_FALSE(iterator.hasNext());
    ++iterator;
    EXPECT_EQ(iterator, array.end());
}

TEST(ArrayTest, RangeForCanModifyElements) {
    Array<int> array;
    array.insert(1);
    array.insert(2);
    array.insert(3);

    for (int& value : array) {
        value *= 2;
    }

    EXPECT_EQ(array[0], 2);
    EXPECT_EQ(array[1], 4);
    EXPECT_EQ(array[2], 6);
}

TEST(ArrayTest, ConstRangeForCanReadElements) {
    Array<int> array;
    array.insert(1);
    array.insert(2);
    array.insert(3);
    const Array<int>& view = array;

    int sum = 0;
    for (const int value : view) {
        sum += value;
    }

    EXPECT_EQ(sum, 6);
}

TEST(ArrayTest, EmptyRangeForDoesNotRun) {
    Array<int> array(0);
    int visits = 0;

    for ([[maybe_unused]] int value : array) {
        ++visits;
    }

    EXPECT_EQ(visits, 0);
}

TEST(ArrayTest, ZeroCapacityCanGrow) {
    Array<int> array(0);

    EXPECT_EQ(array.insert(10), 0);
    EXPECT_EQ(array.insert(20), 1);

    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 20);
}

TEST(ArrayTest, InsertOwnElementWhileGrowing) {
    Array<std::string> array(2);
    const std::string first(100, 'A');
    const std::string second(100, 'B');
    array.insert(first);
    array.insert(second);

    //Буфер заполнен: вставка вызовет и рост, и сдвиг элементов.
    array.insert(0, array[1]);

    ASSERT_EQ(array.size(), 3);
    EXPECT_EQ(array[0], second);
    EXPECT_EQ(array[1], first);
    EXPECT_EQ(array[2], second);
}

TEST(ArrayTest, CanInsertAfterRemovingAllElements) {
    Array<std::string> array(2);
    array.insert("first");
    array.insert("second");

    array.remove(0);
    array.remove(0);
    ASSERT_EQ(array.size(), 0);
    EXPECT_EQ(array.begin(), array.end());

    array.insert("reused");
    ASSERT_EQ(array.size(), 1);
    EXPECT_EQ(array[0], "reused");
}

TEST(ArrayTest, CopySelfAssignmentPreservesValues) {
    Array<std::string> array;
    array.insert(std::string(100, 'A'));
    array.insert(std::string(100, 'B'));
    const Array<std::string>& alias = array;

    array = alias;

    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(array[0], std::string(100, 'A'));
    EXPECT_EQ(array[1], std::string(100, 'B'));
    array.insert("still usable");
    EXPECT_EQ(array.size(), 3);
    EXPECT_EQ(array[2], "still usable");
}

namespace {

struct LifetimeTracked {
    inline static int alive = 0;
    int value;

    explicit LifetimeTracked(int value) : value(value) { ++alive; }
    LifetimeTracked(const LifetimeTracked& other) : value(other.value) { ++alive; }
    LifetimeTracked(LifetimeTracked&& other) noexcept : value(other.value) { ++alive; }
    ~LifetimeTracked() { --alive; }
};

struct CopyOnly {
    int value;

    explicit CopyOnly(int value) : value(value) {}
    CopyOnly(const CopyOnly&) = default;
    CopyOnly(CopyOnly&&) = delete;
};

} //namespace

TEST(ArrayTest, ObjectsAreDestroyedOnRemoveAndArrayDestruction) {
    ASSERT_EQ(LifetimeTracked::alive, 0);
    {
        LifetimeTracked first(10);
        LifetimeTracked second(20);
        EXPECT_EQ(LifetimeTracked::alive, 2);
        {
            Array<LifetimeTracked> array(1);
            //Резервирование памяти не создаёт объекты элементов
            EXPECT_EQ(LifetimeTracked::alive, 2);
            array.insert(first);
            EXPECT_EQ(LifetimeTracked::alive, 3);
            array.insert(second); // Рост буфера.
            EXPECT_EQ(LifetimeTracked::alive, 4);

            array.remove(0); //Уничтожение и сдвиг оставшегося элемента
            ASSERT_EQ(array.size(), 1);
            EXPECT_EQ(array[0].value, 20);
            EXPECT_EQ(LifetimeTracked::alive, 3);
        }
        EXPECT_EQ(LifetimeTracked::alive, 2);
    }
    EXPECT_EQ(LifetimeTracked::alive, 0);
}

TEST(ArrayTest, CopyOnlyTypeSupportsGrowthAndShifts) {
    Array<CopyOnly> array(1);
    const CopyOnly first(10);
    const CopyOnly second(20);
    const CopyOnly third(30);

    array.insert(first);
    array.insert(second); //Рост должен использовать копирование
    array.insert(1, third); //Ещё один рост и сдвиг вправо

    ASSERT_EQ(array.size(), 3);
    EXPECT_EQ(array[0].value, 10);
    EXPECT_EQ(array[1].value, 30);
    EXPECT_EQ(array[2].value, 20);

    array.remove(0); //Сдвиг влево тоже должен работать без move
    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(array[0].value, 30);
    EXPECT_EQ(array[1].value, 20);
}
