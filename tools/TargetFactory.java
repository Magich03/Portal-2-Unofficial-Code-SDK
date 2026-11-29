// Targeted, explicitly partial Ghidra analysis; never executes the input DLL.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Symbol;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

public class TargetFactory extends GhidraScript {
    public void run() throws Exception {
        String[] args=getScriptArgs();
        if(args.length!=1)throw new IllegalArgumentException("Output path required");
        Address start=null;
        for(Symbol s:currentProgram.getSymbolTable().getSymbols("CreateInterface")) {
            if(s.getAddress().isMemoryAddress()){start=s.getAddress();break;}
        }
        if(start==null)throw new IllegalStateException("No CreateInterface export");
        DecompInterface dec=new DecompInterface();
        if(!dec.openProgram(currentProgram))throw new IllegalStateException(dec.getLastMessage());
        try(PrintWriter out=new PrintWriter(Files.newBufferedWriter(Path.of(args[0]),StandardCharsets.UTF_8))){
            out.println("PARTIAL TARGETED ANALYSIS: automatic whole-program analysis disabled.");
            out.println("Input: "+currentProgram.getExecutablePath());
            out.println("SHA256: "+currentProgram.getExecutableSHA256());
            for(int depth=0;depth<3&&start!=null;depth++){
                disassemble(start);
                Function fn=getFunctionAt(start);
                if(fn==null)fn=createFunction(start,"factory_"+start);
                if(fn==null)throw new IllegalStateException("Could not create function "+start);
                out.println("\nFunction: "+fn.getName()+" at "+start);
                DecompileResults result=dec.decompileFunction(fn,60,monitor);
                if(result.decompileCompleted())out.println(result.getDecompiledFunction().getC());
                else out.println("Decompilation failed: "+result.getErrorMessage());
                Address next=null;
                for(Instruction ins:currentProgram.getListing().getInstructions(fn.getBody(),true)) {
                    out.println(ins.getAddress()+": "+ins);
                    if(ins.getFlowType().isJump()&&!ins.getFlowType().isConditional()&&ins.getFlows().length==1)next=ins.getFlows()[0];
                }
                if(next!=null&&fn.getBody().contains(next))next=null;
                start=next;
            }
        }finally{dec.dispose();}
    }
}
