// Disassemble a function (by name or 0xADDR) or a range: Disasm.java <out_file> <target>... ; target = name | 0xADDR | 0xA-0xB (Ghidra addresses, image base .so+0x10000)
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.*;
import java.io.*;

public class Disasm extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        PrintWriter out = new PrintWriter(new FileWriter(a[0]));
        Listing l = currentProgram.getListing();
        FunctionManager fm = currentProgram.getFunctionManager();
        for (int i = 1; i < a.length; i++) {
            String t = a[i];
            AddressSetView set = null;
            if (t.contains("-")) {
                String[] p = t.split("-");
                set = new AddressSet(toAddr(p[0]), toAddr(p[1]));
            } else {
                Function f = null;
                if (t.startsWith("0x")) f = fm.getFunctionContaining(toAddr(t));
                else for (Symbol s : currentProgram.getSymbolTable().getSymbols(t)) { f = fm.getFunctionAt(s.getAddress()); if (f != null) break; }
                if (f == null) { out.println("// not found: " + t); continue; }
                out.println("// ===== " + f.getName() + " @ " + f.getEntryPoint() + " =====");
                set = f.getBody();
            }
            for (Instruction ins : l.getInstructions(set, true)) {
                out.println(ins.getAddress() + ": " + String.format("%08x", ins.getByte(0) & 0xff | (ins.getByte(1) & 0xff) << 8 | (ins.getByte(2) & 0xff) << 16 | (ins.getByte(3) & 0xff) << 24) + "  " + ins);
            }
        }
        out.close();
    }
}
