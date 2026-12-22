// Decompile the functions at the given addresses into one text file: Decomp.java <out file> <addr> [addr...]
import ghidra.app.script.GhidraScript; import ghidra.app.decompiler.*; import ghidra.program.model.listing.*; import ghidra.program.model.address.*;
import java.io.*;
public class Decomp extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs(); DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    try (PrintWriter w = new PrintWriter(new FileWriter(a[0]))) {
      for (int i = 1; i < a.length; i++) {
        Address x = toAddr(Long.parseLong(a[i], 16)); Function f = getFunctionContaining(x);
        if (f == null) { disassemble(x); f = createFunction(x, null); }
        if (f == null) { w.println("// no function at " + a[i]); continue; }
        DecompileResults r = d.decompileFunction(f, 60, monitor);
        w.println("// ==== " + a[i] + " in " + f.getEntryPoint()); w.println(r.decompileCompleted() ? r.getDecompiledFunction().getC() : "// failed: " + r.getErrorMessage());
      }
    }
  }
}
