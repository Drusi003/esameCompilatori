#include "LocalOpts.h"

//Funzione utilizzata per la selezione dei pass
bool add_passes(FunctionPassManager &FPM, StringRef Name) {
  if (Name == "algebraic_identity" ) {
    FPM.addPass(AlgebraicIdentityPass());
    return true;
  }
    else if (Name == "strength_reduction") {
        FPM.addPass(StrengthReductionPass());
        return true;
    }
    else if (Name == "multi_instruction_optimization") {
        FPM.addPass(MultiInstructionPass());
        return true;
    }
  return false;
}

//Funzione chiamata ijnizialmente che chiama la selezione dei pass
extern "C" LLVM_ATTRIBUTE_WEAK::llvm::PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return {
    LLVM_PLUGIN_API_VERSION, "LocalOpt", LLVM_VERSION_STRING,
    [](PassBuilder &PB) {
      PB.registerPipelineParsingCallback(
          [](StringRef Name, FunctionPassManager &FPM,
             ArrayRef<PassBuilder::PipelineElement>) {
                return add_passes(FPM, Name);
          });
    }
  };
}