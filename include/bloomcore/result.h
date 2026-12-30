#pragma once

namespace bloom {

enum class Status {
    Ok,
    NotFound,
    AlreadyExists,
    InvalidArgument,
    Unsupported,
    OutOfRange,
    IoError,
};

inline const char* toString(Status s) {
    switch (s) {
        case Status::Ok: return "Ok";
        case Status::NotFound: return "NotFound";
        case Status::AlreadyExists: return "AlreadyExists";
        case Status::InvalidArgument: return "InvalidArgument";
        case Status::Unsupported: return "Unsupported";
        case Status::OutOfRange: return "OutOfRange";
        case Status::IoError: return "IoError";
    }
    return "Unknown";
}

// Value plus status. `value` is only meaningful when ok() is true.
template <typename T>
struct Result {
    Status status = Status::NotFound;
    T value{};
    bool ok() const { return status == Status::Ok; }
};

}  // namespace bloom
