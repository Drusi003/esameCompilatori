//-----------------------------------------------------------------------------
// Strength Reduction Pass implementation
//-----------------------------------------------------------------------------

// Low level come codice da riguardare e reimplementare


#include "LocalOpts.h"
#include <cmath>

PreservedAnalyses StrengthReductionPass::run(Function &F, FunctionAnalysisManager &) {
    bool Changed = false;
    for (auto &BB : F) {
        for (Instruction &Inst : BB) {

            // Consideriamo solo le operazioni di moltiplicazione e divisione
            bool isDiv = (Inst.getOpcode() == Instruction::SDiv);
            bool isMul = (Inst.getOpcode() == Instruction::Mul);

            // Se non è né una moltiplicazione né una divisione, salta
            if(isDiv || isMul) {
                Value *op; // Operando della moltiplicazione/divisione
                ConstantInt *intOp; // Operando costante intera
                Instruction *newInst; // Nuova istruzione da inserire

                // Consideriamo presente la constant propagation (CP)
                intOp = dyn_cast<ConstantInt>(Inst.getOperand(1)); // Proviamo a castare il secondo operando a costante intera (deve essere un numero)
                if (intOp) op = Inst.getOperand(0);
                else {
                    intOp = dyn_cast<ConstantInt>(Inst.getOperand(0));
                    if (intOp){
                        // per la divisione non la facciamo perchè non si riuscirebbe a fare un approssimazione con shift
                        if (!isDiv) op = Inst.getOperand(1); // La divisione deve avere il numero deve essere al denominatore  
                    } 
                }

                // se abbiamo trovato un operando costante, verifichiamo se è una potenza di due (o vicina)
                if (intOp) {
                    
                    int x = intOp->getSExtValue(); // Otteniamo il valore intero della costante
                    // llvm::isPowerOf2 verifica se un numero è potenza di 2
                    bool powerOfTwoMinus1 = llvm::isPowerOf2_64(x - 1); // es. x = 17 
                    bool powerOfTwo = llvm::isPowerOf2_64(x);   // es. x = 16
                    bool powerOfTwoPlus1 = llvm::isPowerOf2_64(x + 1); // es. x = 15

                    if(isDiv && !powerOfTwo) continue; // Se è una divisione e non è anche un powerOfTwo 
                    
                    if(powerOfTwo || powerOfTwoMinus1 || powerOfTwoPlus1) {
                        // Calcoliamo la potenza di 2 più vicina
                        // x = 3; così evitiamo di avere entrambi i casi powerOfTwoMinus1 e powerOfTwoPlus1
                        int pow;
                        if (powerOfTwo) pow = floor(log2(x));
                        else if (powerOfTwoPlus1) pow = floor(log2(x)) + 1;
                        else pow = floor(log2(x)) - 1;

                        // Creiamo la costante per lo shift
                        auto *pow_value = ConstantInt::get(op->getType(), pow); // op->getType() -> Dimensione dell'intero (es. i32 o i64)
                        
                        // Determiniamo il tipo di shift (left o right)
                        Instruction::BinaryOps shiftType = isDiv ? Instruction::LShr : Instruction::Shl;

                        // Creiamo l'istruzione di shift e la inseriamo dopo l'istruzione corrente
                        BinaryOperator *Shift = BinaryOperator::Create(shiftType, op, pow_value);
                        Shift->insertAfter(&Inst);
                        newInst = Shift;

                        // A questo punto, se non è un powerOfTwo non è neanche una isDiv
                        if(!powerOfTwo && !isDiv) {
                            Instruction::BinaryOps opType;
                            if (powerOfTwoPlus1) opType = Instruction::Sub; // x = 15 -> (x << 4) - x
                            else opType = Instruction::Add; // x = 17 -> (x << 4) + x

                            auto *opInst = BinaryOperator::Create(opType, Shift, op);
                            opInst->insertAfter(Shift);
                            newInst = opInst;
                        }
                        
                        Inst.replaceAllUsesWith(newInst); // NB: replaceAllUsesWith non rimuove le istruzioni (default: dce=1)
                        Changed = true;
                    }
                }
            }
        }
    } 

    errs() << F.getName() << ": ";

    if (Changed) { errs() << "Transformed by StrengthReductionPass\n"; }
    else { errs() << "Not Transformed by StrengthReductionPass\n"; }

    return PreservedAnalyses::all();
}

