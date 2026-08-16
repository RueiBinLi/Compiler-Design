#include "sema/SymbolTable.hpp"

// SymbolEntry

std::string SymbolEntry::getName() const {
    return m_name;
}

SymbolKind SymbolEntry::getKind() const {
    return m_kind;
}

int SymbolEntry::getLevel() const {
    return m_level;
}

PTypeSharedPtr SymbolEntry::getType() const {
    return m_type;
}

std::string SymbolEntry::getAttribute() const {
    return m_attribute;
}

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

void dumpDemarcation(const char chr) {
    for (size_t i = 0; i < 110; i++) {
        printf("%c", chr);
    }
    puts("");
}

std::string symbolKindToString(SymbolKind kind) {
    switch (kind) {
    case SymbolKind::program:
        return "program";
    case SymbolKind::function:
        return "function";
    case SymbolKind::parameter:
        return "parameter";
    case SymbolKind::variable:
        return "variable";
    case SymbolKind::loop_var:
        return "loop_var";
    case SymbolKind::constant:
        return "constant";
    default:
        return "unknown";
    }
}

void SymbolTable::dump() const {
    dumpDemarcation('=');
    printf("%-33s%-11s%-11s%-17s%-11s\n", "Name", "Kind", "Level", "Type", "Attribute");

    dumpDemarcation('-');
    for (const auto &entry : m_entries) {
        printf("%-33s", entry.getName().c_str());
        printf("%-11s", symbolKindToString(entry.getKind()).c_str());
        
        if (entry.getLevel() == 0) {
            printf("%d%-10s", entry.getLevel(), "(global)");
        } else {
            printf("%d%-10s", entry.getLevel(), "(local)");
        }

        printf("%-17s", entry.getType()->getPTypeCString());
        printf("%-11s", entry.getAttribute().c_str());

        puts("");
    }
    dumpDemarcation('-');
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

SymbolEntry *SymbolManager::lookupLoopVar(const std::string &name) {
    for (auto i = static_cast<int>(m_tables.size()) - 1; i >= 0; i--) {
        SymbolEntry *entry = m_tables[i].lookupLocal(name);

        if (entry != nullptr && entry->getKind() == SymbolKind::loop_var) {
            return entry;
        }
    }
    return nullptr;
}

int SymbolManager::currentLevel() const {
    return static_cast<int>(m_tables.size()) - 1; // the size is unsigned. We need to convert it to int to avoid underflow
}