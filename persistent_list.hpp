#ifndef PRACTICE3_PERSISTENT_LIST_HPP
#define PRACTICE3_PERSISTENT_LIST_HPP

#include <cstddef>
#include <functional>
#include <optional>

// Неизменяемый односвязный список целых чисел. Рассчитан на один поток.
class PersistentList {
public:
    using Transform = std::function<int(int)>;
    using Predicate = std::function<bool(int)>;
    using Combine = std::function<int(int, int)>;

    PersistentList() noexcept = default;
    PersistentList(const PersistentList& other) noexcept;
    PersistentList(PersistentList&& other) noexcept;
    PersistentList& operator=(const PersistentList& other) noexcept;
    PersistentList& operator=(PersistentList&& other) noexcept;
    ~PersistentList();


    [[nodiscard]] PersistentList prepend(int value) const;
    [[nodiscard]] std::optional<int> head() const noexcept;
    [[nodiscard]] PersistentList tail() const noexcept;
    [[nodiscard]] PersistentList map(const Transform& f) const;
    [[nodiscard]] PersistentList filter(const Predicate& keep) const;
    [[nodiscard]] int fold(int initial, const Combine& f) const;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;

    // Для проверки разделения хвоста: сравнивает узлы, а не значения.
    [[nodiscard]] bool same_chain(const PersistentList& other) const noexcept;
    static std::size_t created_nodes() noexcept;
    static std::size_t live_nodes() noexcept;

private:
    struct Node;
    Node* first_ = nullptr;
    static std::size_t created_;
    static std::size_t live_;

    // Принимает уже учтённую ссылку (новый узел или результат retain).
    explicit PersistentList(Node* owned) noexcept;
    static Node* retain(Node* node) noexcept;
    static void release(Node* node) noexcept;
};

#endif