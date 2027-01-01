#pragma once
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class Registry {
public:
    // Trả false nếu item rỗng hoặc trùng tên
    bool add(std::unique_ptr<T> item) {
        const bool is_null = item == nullptr;
        if (is_null) {
            return false;
        }
        const std::string name = item->name();
        return items.try_emplace(name, std::move(item)).second;
    }

    // Trả nullptr nếu không tìm thấy
    T* find(const std::string& name) const {
        const auto position = items.find(name);
        const bool is_missing = position == items.end();
        return is_missing ? nullptr : position->second.get();
    }

    std::vector<T*> all() const {
        std::vector<T*> result;
        for (const auto& [name, item] : items) {
            result.push_back(item.get());
        }
        return result;
    }

private:
    std::map<std::string, std::unique_ptr<T>> items;
};
