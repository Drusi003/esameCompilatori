#include "LocalOpts.h"

PreservedAnalyses AlgebraicIdentityPass::run(Function &F, FunctionAnalysisManager &) {
  bool Changed = false;

  for (auto &BB : F) {
    for (Instruction &Inst : BB) {
      if (!Inst.isBinaryOp()) continue;
      // Prendiam i valori dei due operandi
      Value *op1 = Inst.getOperand(0);
      Value *op2 = Inst.getOperand(1);
      // Costanti per le sostituzioni
      Value *zero = ConstantInt::get(Inst.getType(), 0);
      Value *one = ConstantInt::get(Inst.getType(), 1);

      // Proviamo a castare gli operandi a costanti intere, questo ci permette di identificare i pattern (isZero(), isOne())
      ConstantInt *intOp1 = dyn_cast<ConstantInt>(op1);
      ConstantInt *intOp2 = dyn_cast<ConstantInt>(op2);
      
      // Match patterns like x + 0, x * 1, x - 0, x / 1
      // Inst.replaceAllUsesWith("operand") sostituisce tutte le occorrenze di Inst con "operand"
      switch(Inst.getOpcode()) {
        case Instruction::Add:
          if (intOp1 && intOp1->isZero()) Inst.replaceAllUsesWith(op2);
          else if (intOp2 && intOp2->isZero()) Inst.replaceAllUsesWith(op1);
          Changed = true;
          break;

        case Instruction::Sub:
          if (op1 == op2) Inst.replaceAllUsesWith(zero);
          else if (intOp2 && intOp2->isZero()) Inst.replaceAllUsesWith(op1); // NO: b = 0 - a
          Changed = true;
          break;

        case Instruction::Mul:
          if(intOp1) {
            if (intOp1->isZero()) Inst.replaceAllUsesWith(zero);
            else if (intOp1->isOne()) Inst.replaceAllUsesWith(op2);
            Changed = true;
          } 
          else if(intOp2) {
            if (intOp2->isZero()) Inst.replaceAllUsesWith(zero);
            else if (intOp2->isOne()) Inst.replaceAllUsesWith(op1);
            Changed = true;
          }
          break;

        case Instruction::SDiv:
          if (op1 == op2) Inst.replaceAllUsesWith(one);
          else if(intOp1 && intOp1->isZero()) Inst.replaceAllUsesWith(zero);
          else if(intOp2 && intOp2->isOne()) Inst.replaceAllUsesWith(op1);
          Changed = true;
          break;
      }
    } 
  }

  errs() << F.getName() << ": ";

  if (Changed) {
    errs() << "Transformed by AlgebraicIdentityPass\n";
  }
    else {
    errs() << "Not Transformed by AlgebraicIdentityPass\n";
  }

  return PreservedAnalyses::all();
}