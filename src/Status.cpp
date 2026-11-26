#include "bank/Status.h"

namespace bank {

std::string_view describe(Status status) {
    switch (status) {
        case Status::Ok:                   return "Success";
        case Status::InvalidAmount:        return "Amount must be greater than $0.00";
        case Status::InsufficientFunds:    return "Insufficient funds";
        case Status::BalanceLimitExceeded: return "Transaction would exceed the maximum account balance";
        case Status::AccountNotFound:      return "No such account";
        case Status::AccountNotEmpty:      return "Account still has a balance; withdraw all funds before closing it";
        case Status::NoOwners:             return "An account needs at least one owner";
        case Status::TooManyOwners:        return "Account already has the maximum number of owners";
        case Status::DuplicateOwner:       return "That person is already an owner of this account";
        case Status::OwnerNotFound:        return "Owner not found on this account";
        case Status::LastOwner:            return "Cannot remove the only owner of an account";
        case Status::InvalidName:          return "Name must be 1-100 printable characters";
        case Status::InvalidDateOfBirth:   return "Date of birth must be a real date between 1900 and today";
        case Status::InvalidAddress:       return "Address must be 1-200 printable characters";
    }
    return "Unknown status";
}

} // namespace bank
