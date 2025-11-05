#ifndef EXCEPTION_H
#define EXCEPTION_H

#include <QException>

class MyException : public QException
{
public:
    explicit MyException(const QString& message) : message_(message.toStdString()) {}

    void raise() const override { throw *this; }
    MyException *clone() const override { return new MyException(*this); }

    const char* what() const noexcept override
    {
        return message_.c_str();
    }

private:
    std::string message_;
};

#endif 
