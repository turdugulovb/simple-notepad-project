#ifndef TEXT_TRANSFORM_H
#define TEXT_TRANSFORM_H

#include <string>
#include <cctype>

class text_transform {
private:
    std::string m_name;

protected:
    text_transform(const std::string &name) : m_name(name) {
    }

public:
    virtual ~text_transform() = default;

    std::string name() const { return m_name; }

    virtual std::string apply(const std::string &text) const = 0;
};

class uppercase_transform : public text_transform {
public:
    uppercase_transform() : text_transform("To Uppercase") {
    }

    std::string apply(const std::string &text) const override {
        std::string result = text;
        for (char &c: result) c = std::toupper(c);
        return result;
    }
};

class lowercase_transform : public text_transform {
public:
    lowercase_transform() : text_transform("To Lowercase") {
    }

    std::string apply(const std::string &text) const override {
        std::string result = text;
        for (char &c: result) c = std::tolower(c);
        return result;
    }
};

class capitalize_transform : public text_transform {
public:
    capitalize_transform() : text_transform("Capitalize Words") {
    }

    std::string apply(const std::string &text) const override {
        std::string result = text;
        bool newWord = true;
        for (char &c: result) {
            if (std::isspace(c)) newWord = true;
            else if (newWord && std::isalpha(c)) {
                c = std::toupper(c);
                newWord = false;
            } else {
                c = std::tolower(c);
            }
        }
        return result;
    }
};

class sentence_case_transform : public text_transform {
public:
    sentence_case_transform() : text_transform("Sentence Case") {
    }

    std::string apply(const std::string &text) const override {
        std::string result = text;
        bool newSentence = true;
        for (char &c: result) {
            if (c == '.' || c == '!' || c == '?') newSentence = true;
            else if (newSentence && std::isalpha(c)) {
                c = std::toupper(c);
                newSentence = false;
            } else if (std::isalpha(c)) {
                c = std::tolower(c);
            }
        }
        return result;
    }
};

class swap_case_transform : public text_transform {
public:
    swap_case_transform() : text_transform("Swap Case") {
    }

    std::string apply(const std::string &text) const override {
        std::string result = text;
        for (char &c: result) {
            if (std::isupper(c)) c = std::tolower(c);
            else if (std::islower(c)) c = std::toupper(c);
        }
        return result;
    }
};

#endif
