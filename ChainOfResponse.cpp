#include <iostream>
#include <string>
#include <memory>
#include <fstream>

enum class Type
{
    WARNING,
    ERROR,
    FATAL_ERROR,
    UNKNOWN_MESSAGE
};

class LogMessage {
public:
    LogMessage(Type type, const std::string& message)
        : type_(type), message_(message) {
    }

    Type type() const 
    {
        return type_;
    }
    const std::string& message() const
    {
        return message_;
    }
private:
    Type type_;
    std::string message_;
};

class Handler
{
public:
    virtual ~Handler() = default;

    void setNext(std::shared_ptr<Handler> next)
    {
        next_ = next;
    }
    virtual void handle(const LogMessage& message)
    {
        if (next_)
        {
            next_->handle(message);
        }
    }
protected:
    std::shared_ptr<Handler> next_;
};

class FatalErrorHandler : public Handler
{
public:
    FatalErrorHandler() = default;
    void handle(const LogMessage& message) override
    {
        if (message.type() == Type::FATAL_ERROR)
        {
            throw std::runtime_error("Fatal_error: " + message.message());
        }
        Handler::handle(message);
    }
};

class ErrorHandler : public Handler
{
public:
    explicit ErrorHandler(const std::string& path) : filePath(path) {}
    void handle(const LogMessage& message) override
    {
        if (message.type() == Type::ERROR)
        {
            std::ofstream fout(filePath, std::ios::app);
            if (fout.is_open())
            {
                fout << "Error: " << message.message() << std::endl;
                fout.close();
            }
        }
        Handler::handle(message);
    }
private:
    std::string filePath;
};

class WarningHandler : public Handler
{
public:
    WarningHandler() = default;
    void handle(const LogMessage& message) override
    {
        if (message.type() == Type::WARNING)
            std::cout << "Warning: " << message.message() << std::endl;
        Handler::handle(message);
    }
};

class UnknownMsgHandler : public Handler
{
public:
    UnknownMsgHandler() = default;
    void handle(const LogMessage& message) override
    {
        if (message.type() == Type::UNKNOWN_MESSAGE)
        {
            throw std::runtime_error("Unknown message: " + message.message());
        }
        Handler::handle(message);
    }
};

int main()
{
    try
    {
        auto fatalHandler = std::make_shared<FatalErrorHandler>();
        auto errorHandler = std::make_shared<ErrorHandler>("errors.txt");
        auto warningHandler = std::make_shared<WarningHandler>();
        auto unknownHandler = std::make_shared<UnknownMsgHandler>();

        warningHandler->setNext(unknownHandler);
        errorHandler->setNext(warningHandler);
        fatalHandler->setNext(errorHandler);

        LogMessage warningMsg(Type::WARNING, "Be careful");
        LogMessage errorMsg(Type::ERROR, "Disk is full");
        LogMessage fatalMsg(Type::FATAL_ERROR, "Stack overflow");
        LogMessage unknownMsg(Type::UNKNOWN_MESSAGE, "Apparentely undefined behavior");

        fatalHandler->handle(warningMsg);
        fatalHandler->handle(errorMsg);
        fatalHandler->handle(fatalMsg);  
        fatalHandler->handle(unknownMsg);
    }
    catch (const std::runtime_error& ex) {
        std::cerr << "Exception: " << ex.what() << std::endl;
    }

    return EXIT_SUCCESS;
}
