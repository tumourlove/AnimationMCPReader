#include "Modules/ModuleManager.h"

class FAnimationMCPReaderModule : public IModuleInterface
{
public:
    virtual void StartupModule() override {}
    virtual void ShutdownModule() override {}
};

IMPLEMENT_MODULE(FAnimationMCPReaderModule, AnimationMCPReader)
