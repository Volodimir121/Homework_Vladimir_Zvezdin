#include "persistent_list.hpp"

#include <utility>

namespace {
// Временный стек значений. Освобождает массив и при исключении из функции пользователя.
class IntStack {
public:
    explicit IntStack(std::size_t capacity)
        : data_(capacity ? new int[capacity] : nullptr) {}
    ~IntStack() { delete[] data_; }
    IntStack(const IntStack&) = delete;
    IntStack& operator=(const IntStack&) = delete;

    void push(int value) noexcept { data_[used_++] = value; }
    int pop() noexcept { return data_[--used_]; }
    bool empty() const noexcept { return used_ == 0; }

private:
    int* data_;
    std::size_t used_ = 0;
};
} // namespace

struct PersistentList::Node {
    const int value;
    Node* const next;
    const std::size_t length;
    std::size_t refs; // Владельцы: объекты списка и предыдущие узлы.
};

std::size_t PersistentList::created_ = 0;
std::size_t PersistentList::live_ = 0;

PersistentList::Node* PersistentList::retain(Node* node) noexcept {
    if (node) ++node->refs;
    return node;
}

void PersistentList::release(Node* node) noexcept {
    // Общий узел останавливает цикл: остальная цепочка всё ещё нужна.
    while (node && --node->refs == 0) {
        Node* next = node->next;
        delete node;
        --live_;
        node = next; // теперь нужно снять ссылку удалённого узла на его хвост
    }
}

PersistentList::PersistentList(Node* owned) noexcept : first_(owned) {}

PersistentList::PersistentList(const PersistentList& other) noexcept
    : first_(retain(other.first_)) {}

PersistentList::PersistentList(PersistentList&& other) noexcept
    : first_(std::exchange(other.first_, nullptr)) {}

PersistentList& PersistentList::operator=(const PersistentList& other) noexcept {
    Node* replacement = retain(other.first_);
    release(first_);
    first_ = replacement;
    return *this;
}

PersistentList& PersistentList::operator=(PersistentList&& other) noexcept {
    if (this != &other) {
        release(first_);
        first_ = std::exchange(other.first_, nullptr);
    }
    return *this;
}

PersistentList::~PersistentList() { release(first_); }

PersistentList PersistentList::prepend(int value) const {
    Node* node = new Node{value, first_, size() + 1, 1};
    retain(first_); // ссылка нового узла на старую голову
    ++created_;
    ++live_;
    return PersistentList(node);
}

std::optional<int> PersistentList::head() const noexcept {
    if (!first_) return std::nullopt;
    return first_->value;
}

PersistentList PersistentList::tail() const noexcept {
    return PersistentList(retain(first_ ? first_->next : nullptr));
}

PersistentList PersistentList::map(const Transform& f) const {
    const PersistentList source(*this); // функция может переназначить внешний объект списка
    IntStack values(source.size());
    for (Node* p = source.first_; p; p = p->next)
        values.push(f(p->value));

    PersistentList result;
    while (!values.empty())
        result = result.prepend(values.pop());
    return result;
}

PersistentList PersistentList::filter(const Predicate& keep) const {
    const PersistentList source(*this);
    Node* removed = source.first_;
    while (removed && keep(removed->value))
        removed = removed->next;
    if (!removed) return source; // в том числе для пустого списка

    IntStack prefix(source.size());
    for (Node* p = source.first_; p != removed; p = p->next)
        prefix.push(p->value);

    Node* suffix = removed->next;
    for (Node* p = suffix; p; p = p->next) {
        if (!keep(p->value)) {
            // Принятый участок перед очередным пропуском потребует новых связей.
            for (Node* q = suffix; q != p; q = q->next)
                prefix.push(q->value);
            suffix = p->next;
        }
    }
    // Весь участок после последнего пропуска разделяется с исходным списком.
    PersistentList result(retain(suffix));
    while (!prefix.empty())
        result = result.prepend(prefix.pop());
    return result;
}

int PersistentList::fold(int initial, const Combine& f) const {
    const PersistentList source(*this);
    for (Node* p = source.first_; p; p = p->next)
        initial = f(initial, p->value);
    return initial;
}

std::size_t PersistentList::size() const noexcept { return first_ ? first_->length : 0; }
bool PersistentList::empty() const noexcept { return first_ == nullptr; }
bool PersistentList::same_chain(const PersistentList& other) const noexcept {
    return first_ == other.first_;
}
std::size_t PersistentList::created_nodes() noexcept { return created_; }
std::size_t PersistentList::live_nodes() noexcept { return live_; }