#include "LocalOpts.h"

bool add_passes(StringRef Name, FunctionPassManager &FPM){
  if (Name == "loop_fusion") {
    FPM.addPass(LoopFusionPass());
    return true;
  }

  return false;
}

//-----------------------------------------------------------------------------
// New PM Registration
//-----------------------------------------------------------------------------
extern "C" LLVM_ATTRIBUTE_WEAK::llvm::PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return {
    LLVM_PLUGIN_API_VERSION, "LocalOpt", LLVM_VERSION_STRING, [](PassBuilder &PB) {
      PB.registerPipelineParsingCallback([](StringRef Name, FunctionPassManager &FPM, ArrayRef<PassBuilder::PipelineElement>) {
          return add_passes(Name, FPM);
        }
      );
    }
  };
}
