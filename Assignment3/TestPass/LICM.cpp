
//-----------------------------------------------------------------------------
// Loop Invariant implementation
//-----------------------------------------------------------------------------

/*
ALGORITMO: 
  • LOOP-INVARIANT:
    • Calcolare le reaching definitions
    • Markare loop-invariant se:
      • Tutte le definizioni di B e C che raggiungono l’istruzione A=B+C si trovano fuori dal loop
      • C’è esattamente una reaching definition per B e C, e si tratta di un’istruzione del loop che è stata marcata loop-invariant   
  
  • CODE MOTION:
    • Calcolare le reaching definitions
    • Trovare le istruzioni loop-invariant
    • Calcolare i dominatori del blocco dove si trovano le istruzioni loop-invariant(dominance tree)
    • Trovare le uscite del loop (i successori fuori dal loop)
    • Le istruzioni candidate alla code motion:
      • Sono loop invariant
      • Si trovano in blocchi che dominano tutte le uscite del loop OPPURE la variabile definita dall’istruzione è dead all’uscita del loop
      • Assegnano un valore a variabili non assegnate altrove nel loop
      • Si trovano in blocchi che dominano tutti i blocchi nel loop che usano la variabile a cui si sta assegnando un valore
      • Eseguire una ricerca depth-first dei blocchi
      • Spostare l’istruzione candidata nel preheader se tutte le istruzioni invarianti da cui questa dipende sono state spostate
  
  • SPOSTIAMO LE ISTRUZIONI
  
*/

#include "LocalOpts.h"
#include <llvm/ADT/SetVector.h>
#include <llvm/Analysis/LoopInfo.h>
#include "llvm/IR/Dominators.h"
#include "llvm/ADT/SmallVector.h"

// Funzione per controllare se un'istruzione è loop invariant 
// L'istruzione è loop invariant se tutti i suoi operandi sono loop invariant
bool isLoopInvariant(SetVector<Instruction*> invariants, Loop &L, Instruction &Inst) {
  // Controlliamo ogni operando dell'istruzione
  for (Value* op : Inst.operands()) { 
    // Sono loop invariant gli operandi costanti o argomenti di funzione
    // "isa()" verifica il tipo dell'oggetto puntato da "op", in questo caso che sia o costante o argomento
    if (isa<Constant>(op) || isa<Argument>(op)) continue;
    
    // L'operando è loop invariant se la sua definizione è esterna al loop,
    // oppure se dentro al loop, non è un PHINode ed è loop invariant 
    if (Instruction* I = dyn_cast<Instruction>(op)) { // Convertiamo "op" in istruzione
      if (!L.contains(I) || (!isa<PHINode>(I) && invariants.contains(I))) // Controllo se l'istruzione è esterna al loop o se è loop invariant
        continue; // l'operando è loop invariant 
    }
     // Se almeno un operando non è loop invariant, l'istruzione non è loop invariant
    return false;
  }
  // Arriva qua se tutti gli operandi sono loop invariant
  return true;
}

// Funzione per eseguire la code motion
bool isMovable(DominatorTree &DT, Loop &L, Instruction &I) {
  SmallVector<BasicBlock*> exitBB; 
  L.getExitBlocks(exitBB); // Uscite del loop inserite in exitBB
  
  outs() << " - Istruzione: " << I << " -> ";

  // ---------- Controllo "Dominanza delle uscite" ---------- 
  bool domExit;
  // Controllo se il blocco dell'istruzione domina tutte le uscite del loop
  // Notiamo che il blocco dell'istruzione è ottenuto con il metodo "getParent()" ed è fisso
  for (BasicBlock* block : exitBB){ 
    // Controllo se il blocco dell'istruzione domina l'uscita corrente,
    // usiamo il metodo "dominates" della Dominator Tree
    domExit = DT.dominates(I.getParent(), block); // getParent() restituisce il blocco dell'istruzione
    if (!domExit) 
      break;
  }
  
  /* ---------- Controllo per procedere: "Dead instruction" ---------- 
    SI Code motion se: 
      "Si trovano in blocchi che dominano tutte le uscite del loop" OPPURE  
      "la variabile definita dall'istruzione è dead all'uscita del loop"
      
    NO code motion, al contrario, se: 
      Se non domina tutte le uscite del loop ED è alive */

  // domExit deve essere true per fare code motion
  // L'istruzione è alive se ha usi fuori dal loop
  if (!domExit){
    // Iteriamo su tutti gli usi dell'istruzione
    for(Use &U : I.uses()){
      // Otteniamo se esiste un uso della istruzione che è un'istruzione
      Instruction* user = dyn_cast<Instruction>(U.getUser());
      if (user){ 
        // Se ogni uso è al di fuori del loop, l'istruzione è alive (altrimenti è morta)
        // Se alive non posso fare code motion
        // Contains() verifica se l'istruzione user è contenuta nel loop L
        if (!L.contains(user)){
          outs() << "domExit: " << domExit << "\n";
          return false;
        }
      }
    }
  }
  
  // Iteriamo su tutti gli usi dell'istruzione
  for (Use &U : I.uses()){  
    // "Assegnano un valore a variabili non assegnate altrove nel loop"
    // Se l'istruzione usata ha più di una definizione interna al loop, non posso fare la code motion
    PHINode* phi = dyn_cast<PHINode>(U.getUser());
    if (phi){
      // Se trovo un PHI node nel loop, allora sto usando una variabile per cui ho altre definizioni
      if (L.contains(phi)){
        outs() << "more reaching definintions \n";
        return false; // Se trovo un PHI node nel loop, allora sto usando una variabile per cui ho altre definizioni
      }
    }

    // "Si trovano in blocchi che dominano tutti i blocchi nel loop che usano la variabile a cui si sta assegnando un valore"
    // Per fare la code motion, il blocco dell'istruzione deve dominare ogni suo uso
    if(!DT.dominates(I.getParent(), U)){
      outs() << "don't dominate all uses \n";
      return false; // Se trovo un uso non dominato dal blocco dell'istruzione, non posso fare la code motion
    }
  }
  outs() << " is movable \n";
  return true; // Se tutte le condizioni sono soddisfatte, posso fare code motion
}

// Funzione per controllare se l'istruzione ha dipendenze non moved (caso in cui non posso fare code motion)
bool hasDependencies(SetVector<Instruction*> moved, Loop &L, Instruction &I) {
  // Controlliamo ogni operando dell'istruzione
  for (Value* op : I.operands()) {
    if (isa<Constant>(op) || isa<Argument>(op)) // Se un operando è costante o argomento di funzione, allora non è una dipendenza
      continue;

    //Se la definizione dell'operando è nel loop e non è stato spostato, allora non posso fare code motion
    Instruction* opInst = dyn_cast<Instruction>(op);
    if (opInst) {
      if (L.contains(opInst) && !moved.contains(opInst))
        return true; 
    }
  }

  return false; // Se non trovo dipendenze non moved, posso fare la code motion
}

PreservedAnalyses LoopInvariantCodeMotionPass::run(Function &F, FunctionAnalysisManager &AM) {
  // Otteniamo le analisi di LoopInfo, struttura dei loop della funzione
  LoopInfo &LI = AM.getResult<LoopAnalysis>(F);
  // Otteniamo la dominance tree della funzione
  DominatorTree &DT = AM.getResult<DominatorTreeAnalysis>(F);

  // Cicla sui loop (solo quelli esterni)
  for (Loop *L : LI) {   
    SetVector<Instruction*> invariants;       // Istruzioni loop invariant
    SetVector<Instruction*> codeMotion;       // Istruzioni candidate alla code motion
    SetVector<Instruction*> moved;            // Istruzioni spostate
    SmallVector<BasicBlock*> exitBB;          // Uscite del loop (blocchi già fuori dal Loop)
    L->getExitBlocks(exitBB);                 // Metodo per ottenere le uscite del Loop

    // Iteriamo sui blocchi del Loop (è di default una Depth First Search in pre-order)
    outs() << "Loop: ";
    for (BasicBlock* BB : L->blocks()) {
      BB->printAsOperand(errs(), false); // Stampa il blocco corrente
      outs() << " | ";

      // Aggiorno il vettore delle istruzioni loop invariant
      // Itero sulle istruzioni del blocco corrente, controllando se sono loop invariant,
      // in tal caso le inserisco nell'insieme.
      for (Instruction &I : *BB){ 
        // Funzione: Vettore delle istruzioni loop invariant, puntatore al loop e istruzione corrente
        if (isLoopInvariant(invariants, *L, I))
          invariants.insert(&I); // Se l'istruzione è loop invariant, la inserisco nell'insieme
      }
    }

    // Se l'istruzione è loop invariant e posso fare code motion, allora la inserisco nell'apposito vettore
    outs() << "\n";
    for (Instruction* I : invariants) { // Itero sulle istruzioni loop invariant, vettore "invariants"
      // Funzione: Dominator tree, puntatore al loop e istruzione corrente
      if (isMovable(DT, *L, *I)) 
        codeMotion.insert(I);  // Se l'istruzione è candidata alla code motion, la inserisco nell'insieme
    }

    outs() << "\n" << "Istruzioni loop invariant: \n";
    for (Instruction* I : invariants) 
      outs() << "  --- " << *I << "\n";
    
    outs () << "Istruzioni code motion: \n";
    for (Instruction* I : codeMotion) 
      outs() << "  --- " << *I << "\n";

    // Per ogni istruzione code motion, se non ha dipendenze non moved allora faccio la code motion
    for (Instruction *I : codeMotion) {
      if (!hasDependencies(moved, *L, *I)){
        // ->getLoopPreheader() ottiene il blocco preheader del loop
        // ->getTerminator() ottiene l'istruzione di terminazione del blocco (branch)
        // ->moveBefore() sposta l'istruzione prima dell'istruzione passata come argomento
        I->moveBefore(L->getLoopPreheader()->getTerminator());  // Sposta l'istruzione alla fine del preheader (ma prima del branch)
        moved.insert(I);                                        // Aggiungo l'istruzione spostata al vettore
      }
    } 

    outs() << "Istruzioni spostate: \n";
    for (Instruction* I : moved) {
      outs() << "  --- " << *I << "\n";
    }
  }

  return PreservedAnalyses::all();
}
