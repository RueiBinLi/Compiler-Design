#ifndef SEMA_SYMBOLTABLE_HPP
#define SEMA_SYMBOLTABLE_HPP

#include "AST/PType.hpp"

#include <string>
#include <vector>
#include <stack>

enum class SymbolKind {
    program,
    function,
    parameter,
    variable,
    loop_var,
    constant
};

class SymbolEntry {
    // name
    // kind
    // level
    // type
    // attribute
    public:
        SymbolEntry(const std::string &name,
                    SymbolKind kind,
                    int level,
                    PTypeSharedPtr type,
                    const std::string &attribute,
                    const std::vector<PTypeSharedPtr> &parameter_types = {},
                    bool has_error = false)
            : m_name(name), m_kind(kind), m_level(level), m_type(type), 
            m_attribute(attribute), m_has_error(has_error), m_parameter_types(parameter_types) {}

        std::string getName() const;
        SymbolKind getKind() const;
        int getLevel() const;
        PTypeSharedPtr getType() const;
        std::string getAttribute() const;

        void setHasError() {
            m_has_error = true;
        }

        bool hasError() const {
            return m_has_error;
        }

        const std::vector<PTypeSharedPtr> &getParameterTypes() const { return m_parameter_types; }

    private:
        std::string m_name;
        SymbolKind m_kind;
        int m_level;
        PTypeSharedPtr m_type;
        std::string m_attribute;

        bool m_has_error = false;
        std::vector<PTypeSharedPtr> m_parameter_types;
};

class SymbolTable {
    // entries
    // add symbol
    // lookup local
    // dump
    public:
        bool addSymbol(const SymbolEntry &entry);
        SymbolEntry *lookupLocal(const std::string &name);
        void dump() const;

    private:
        std::vector<SymbolEntry> m_entries;
};

class SymbolManager {
    // stack of symbol tables
    // push scope
    // pop scope
    // lookup current scope
    // lookup visible scopes
    public:
        void pushScope();
        void popScope();
        SymbolTable &currentScope();

        bool addSymbol(const SymbolEntry &entry);
        SymbolEntry *lookup(const std::string &name);
        SymbolEntry *lookupLocal(const std::string &name);
        SymbolEntry *lookupLoopVar(const std::string &name);

        int currentLevel() const;
    
    private:
        std::vector<SymbolTable> m_tables;
};

#endif