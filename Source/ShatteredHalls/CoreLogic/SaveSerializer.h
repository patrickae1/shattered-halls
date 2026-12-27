#pragma once

#include "CoreLogic/CoreTypes.h"
#include <string>

namespace ShatteredCore
{

class SaveSerializer
{
public:
    static std::string SerializeToJson(const SaveSnapshot& Snapshot);
    static bool DeserializeFromJson(const std::string& JsonText, SaveSnapshot& OutSnapshot, std::string& OutError);
};

} // namespace ShatteredCore
