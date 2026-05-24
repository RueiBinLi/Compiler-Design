#include "sema/SymbolTable.hpp"

// SymbolTable

bool SymbolTable::addSymbol(const SymbolEntry &entry) {
    if (lookupLocal(entry.getName()) != nullptr) {
        return false;
    }

    m_entries.emplace_back(entry);
    return true;
}

SymbolEntry *SymbolTable::lookupLocal(const std::string &name) {
    for (auto &entry : m_entries) {
        if (entry.getName() == name) {
            return &entry;
        }
    }
    return nullptr;
}

// SymbolManager

void SymbolManager::pushScope() {
    m_tables.emplace_back();
}

void SymbolManager::popScope() {
    m_tables.pop_back();
}

SymbolTable &SymbolManager::currentScope() {
    return m_tables.back();
}

bool SymbolManager::addSymbol(const SymbolEntry &entry) {
    return currentScope().addSymbol(entry);
}

SymbolEntry *SymbolManager::lookup(const std::string &name) {
    for (auto i = static_cast<int>(m_tables.size()) - 1; i >= 0; i--) {
        SymbolEntry *entry = m_tables[i].lookupLocal(name);

        if (entry != nullptr) {
            return entry;
        }
    }
    return nullptr;
}

SymbolEntry *SymbolManager::lookupLocal(const std::string &name) {
    return currentScope().lookupLocal(name);
}

int SymbolManager::currentLevel() const {
    return static_cast<int>(m_tables.size()) - 1; // the size is unsigned. We need to convert it to int to avoid underflow
}