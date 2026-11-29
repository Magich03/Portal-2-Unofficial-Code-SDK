// Targeted reference inspection only: does not execute the input binary.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.io.PrintWriter;

public class TargetRva extends GhidraScript {
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) throw new IllegalArgumentException("Output path and hexadecimal RVAs required");
        DecompInterface dec = new DecompInterface();
        try (PrintWriter out = new PrintWriter(Files.newBufferedWriter(Path.of(args[0]), StandardCharsets.UTF_8))) {
            out.println("PARTIAL TARGETED ANALYSIS; whole-program automatic analysis disabled");
            out.println("Input: " + currentProgram.getExecutablePath());
            out.println("SHA256: " + currentProgram.getExecutableSHA256());
            if (!dec.openProgram(currentProgram)) throw new IllegalStateException(dec.getLastMessage());
            for (int i = 1; i < args.length; ++i) {
                Address address = currentProgram.getImageBase().add(Long.parseUnsignedLong(args[i].replaceFirst("^0x", ""), 16));
                disassemble(address);
                Function fn = getFunctionAt(address);
                if (fn == null) fn = createFunction(address, "target_" + args[i]);
                if (fn == null) throw new IllegalStateException("Cannot create function at " + address);
                dec.flushCache();
                DecompileResults result = dec.decompileFunction(fn, 60, monitor);
                if (!result.decompileCompleted()) throw new IllegalStateException(result.getErrorMessage());
                out.println("\nRVA: " + args[i] + "; address: " + address);
                out.println(result.getDecompiledFunction().getC());
                out.flush();
            }
        } finally {
            dec.dispose();
        }
    }
}
