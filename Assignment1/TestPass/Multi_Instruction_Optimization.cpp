//-----------------------------------------------------------------------------
// Multi-Instruction Optimization Pass implementation
//-----------------------------------------------------------------------------

#include "LocalOpts.h"

/*
    Nota per la rilettura:
    b = a + 1; // "used" si riferisce alla seconda istruzione che controlliamo, quella usata dalla prima
    c = b - 1; // "inst" si riferisce alla prima istruzione che controlliamo (originale)
    c = a      // Risultato dell'ottimizzazione, poichè c = a + 1 - 1 = a
  */


bool isOptimizableInstruction(int instOpCode, int usedOpCode, int instNumber, int usedNumber, bool isFirstInstOpNumber, bool isFirstUsedOpNumber) {
  // Caso 1: Stessi numeri con operazioni inverse
  if(instNumber == usedNumber) {
    // x = (a+3 || 3+a) ; y = x-3 => y=a
    if(usedOpCode == Instruction::Add && instOpCode == Instruction::Sub && !isFirstInstOpNumber)
      return true;
    
    // x = a-3 ; y = (x+3 || 3+x) => y=a
    if(usedOpCode == Instruction::Sub && instOpCode == Instruction::Add && !isFirstUsedOpNumber)
      return true;
    
    // x = (a*3 || 3*a) ; y = x/3 => y=a
    if(usedOpCode == Instruction::Mul && instOpCode == Instruction::SDiv && !isFirstInstOpNumber)
      return true;
    
    // x = 3-a ; y = 3-x => y=a
    if(usedOpCode == Instruction::Sub && instOpCode == Instruction::Sub && isFirstInstOpNumber && isFirstUsedOpNumber)
      return true;
  }
  
  // Caso 2: Numeri opposti con addizioni
  // x = (a+(-3) || (-3)+a) ; y = (x+3 || 3+x) => y=a (e viceversa)
  if(instNumber == -usedNumber && usedOpCode == Instruction::Add && instOpCode == Instruction::Add)
    return true;
  
  return false;
}


PreservedAnalyses MultiInstructionPass::run(Function &F, FunctionAnalysisManager &) {
  bool Changed = false;
  for (auto &BB : F) {
      for (Instruction &Inst : BB) {

        if(Inst.getOpcode() == Instruction::Add || Inst.getOpcode() == Instruction::Sub || Inst.getOpcode() == Instruction::SDiv) {

          // Istruzione originale
          ConstantInt *intOp; // Operando numerico dell'istruzione originale
          Instruction *instUsed;  // Operando registro dell'originale (istruzione usata)
          
          bool isFirstInstOpNumber;  // True se il primo operando dell'istruzione originale è un numero, false altrimenti
          
          // Controllo se uno dei due operandi è un numero
          
          // Proviamo a castare il secondo operando a costante intera (deve essere un numero)
          intOp = dyn_cast<ConstantInt>(Inst.getOperand(1)); 
          if (intOp) {
            // Il secondo operando è un numero
            // L'altro operando deve essere un'istruzione (registro)
            instUsed = dyn_cast<Instruction>(Inst.getOperand(0));
            isFirstInstOpNumber = false;
          } else {
            // Proviamo a castare il primo operando a costante intera (deve essere un numero)
            intOp = dyn_cast<ConstantInt>(Inst.getOperand(0));
            if (intOp){
              // Il primo operando è un numero
              // L'altro operando deve essere un'istruzione (registro)
              instUsed = dyn_cast<Instruction>(Inst.getOperand(1));
              isFirstInstOpNumber = true;
            } 
          }
          
          if(instUsed){ // I due operandi sono entrambi registri o numeri
          
            // Istruzione usata dall'originale
            ConstantInt *usedOp; // Operando numerico
            Value *replaceRegister;    // Operando registro con cui rimpiazziamo l'originale
            bool isFirstUsedOpNumber;  // True se il primo operando dell'istruzione utilizzata è un numero, false altrimenti
            
            // Proviamo a castare il secondo operando a costante intera (deve essere un numero)
            usedOp = dyn_cast<ConstantInt>(instUsed->getOperand(0)); 
            if (usedOp) {
              // Il secondo operando è un numero
              // L'altro operando deve essere un'istruzione (registro)
              replaceRegister = instUsed->getOperand(1); // No cast perchè è un Value
              isFirstUsedOpNumber = true;
            } else {
              // Proviamo a castare il primo operando a costante intera (deve essere un numero)
              usedOp = dyn_cast<ConstantInt>(instUsed->getOperand(1)); 
              if (usedOp){
                // Il primo operando è un numero
                // L'altro operando deve essere un'istruzione (registro)
                replaceRegister = instUsed->getOperand(0); // No cast perchè è un Value
                isFirstUsedOpNumber = false;
              } 
            }
          
            if(!usedOp) continue; // I due operandi sono entrambi registri o numeri
            
            int instNumber = cast<ConstantInt>(intOp)->getSExtValue(); // Valore del numero nell'operazione originale
            int usedNumber = cast<ConstantInt>(usedOp)->getSExtValue(); // Valore del numero nell'operazione usata
            
            if(isOptimizableInstruction(Inst.getOpcode(), instUsed->getOpcode(), instNumber, usedNumber, isFirstInstOpNumber, isFirstUsedOpNumber)) {
                Inst.replaceAllUsesWith(replaceRegister);
                Changed = true;
            }
          }
        } 
      } 

  }

  errs() << F.getName() << ": ";

  if(Changed) errs() << "Transformed by MultiInstructionPass \n";
  else errs() << "Not Transformed by MultiInstructionPass\n";
    
  return PreservedAnalyses::all();
}


