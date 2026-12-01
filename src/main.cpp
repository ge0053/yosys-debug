
#include "kernel/yosys.h"

#include <algorithm>
#include <string>
#include <vector>

USING_YOSYS_NAMESPACE
PRIVATE_NAMESPACE_BEGIN

static const RTLIL::IdString KEEP_ATTR = ID(keep);
static int count_debug(
    RTLIL::Design *design,
    RTLIL::Module *module,
    RTLIL::Module *top)
{
// Intern all custom identifiers in this design's TwinePool.
        RTLIL::IdString mark_debug =
            design->twines().add("\\mark_debug");
    int total = 0;

    for (auto wire : module->wires()) {
        if (wire->attributes.count(mark_debug))
            total += wire->width;
    }

    for (auto cell : module->cells()) {

        // Do not traverse into the target debug_sink instance.
        if (module == top && cell->name == "\\debug_sink")
            continue;

        RTLIL::Module *submodule = design->module(cell->type);

        if (submodule == nullptr)
            continue;

        if (submodule->get_bool_attribute(RTLIL::ID::blackbox))
            continue;

        total += count_debug(design, submodule, top);
    }

    return total;
}



struct DebugPreparePass : public Pass {
    DebugPreparePass()
        : Pass("debug_prepare", "prepare debug_sink debug connection") {}

    void execute(std::vector<std::string> args,
                 RTLIL::Design *design) override
    {
 RTLIL::IdString mark_debug =
            design->twines().add("\\mark_debug");

        RTLIL::IdString sink_type =
            design->twines().add("\\debug_sink");

        RTLIL::IdString debug_bits_port =
            design->twines().add("\\debug_bits");

        RTLIL::IdString width_param =
            design->twines().add("\\WIDTH");


        RTLIL::Module *top = design->module("\\top");

        if (!top)
            log_error("Cannot find module \\top\n");

        RTLIL::Cell *debug_sink = top->cell("\\debug_sink");

        if (!debug_sink)
            log_error("Cannot find instance \\debug_sink in \\top\n");

        int width = count_debug(design, top, top);

        log("Found %d bits of debug signals\n", width);
log("Before update:\n");
log("  Cell type: %s\n", debug_sink->type);
log("  Old WIDTH: %s\n",
    debug_sink->getParam("\\WIDTH").as_string().c_str());

debug_sink->setParam(width_param, RTLIL::Const(width, 32));

log("After update:\n");
log("  Cell type: %s\n", debug_sink->type);
log("  New WIDTH: %s\n",
    debug_sink->getParam("\\WIDTH").as_string().c_str());
        // Update parameter.
        //debug_sink->setParam("\\WIDTH", RTLIL::Const(width));

        // Prevent flattening of the debug_sink instance.
        debug_sink->attributes[KEEP_ATTR] = RTLIL::Const(1);

        log("Set debug_sink.WIDTH = %d\n", width);
    }
};



struct DebugConnectPass : public Pass {
    DebugConnectPass()
        : Pass("debug_connect", "connect debug signals to debug_sink") {}

    void execute(std::vector<std::string> args,
                 RTLIL::Design *design) override
    {
 RTLIL::IdString mark_debug =
            design->twines().add("\\mark_debug");
      
        RTLIL::Module *top = design->module("\\top");

        if (!top)
            log_error("Cannot find module \\top\n");

        RTLIL::Cell *debug_sink = top->cell("\\debug_sink");

        if (!debug_sink)
            log_error("Cannot find instance \\debug_sink in \\top\n");

        RTLIL::SigSpec debug_signals;
        int width = 0;

        // After flatten, all non-debug_sink debug wires should be
        // present in the top module.
        for (auto wire : top->wires()) {

            if (!wire->attributes.count(mark_debug))
                continue;

            log("Adding debug wire %s (%d bits)\n",
                wire, wire->width);

            debug_signals.append(wire);
            width += wire->width;
        }

        // Connect concatenated signals to debug_sink.debug_bits.
        debug_sink->setPort("\\debug_bits", debug_signals);

        log("Connected %d debug bits to debug_sink.debug_bits\n", width);

        if (width != debug_signals.size())
            log_error("Internal debug width mismatch\n");
    }
};


struct DebugCollectPass : public Pass
{
    DebugCollectPass()
        : Pass("debug_collect",
               "Collect mark_debug signals into debug_sink")
    {}


    void execute(std::vector<std::string> args,
                 Design *design) override
    {
        (void)args;

        log_header(design, "Executing DEBUG_COLLECT pass.\n");

        // Intern all custom identifiers in this design's TwinePool.
        RTLIL::IdString mark_debug =
            design->twines().add("\\mark_debug");

        RTLIL::IdString sink_type =
            design->twines().add("\\debug_sink");

        RTLIL::IdString debug_bits_port =
            design->twines().add("\\debug_bits");
        
        RTLIL::IdString clk_port =
            design->twines().add("\\clk");

        RTLIL::IdString width_param =
            design->twines().add("\\WIDTH");
        
        RTLIL::IdString bus_width_param =
            design->twines().add("\\BUS_WIDTH");

        for (auto module : design->selected_modules())
        {
            std::vector<RTLIL::Wire *> signals;

            // Find all marked signals.
            for (auto wire : module->wires())
            {
              log("checking wire %s.\n.",wire);
                if (!wire->has_attribute(mark_debug))
                    continue;

                if (wire->get_string_attribute(mark_debug) != "true")
                    continue;

                signals.push_back(wire);
            }

            if (signals.empty())
            {
                std::string name = module->name.str();
                log("2:No marked signals in module %s.\n",
                    name.c_str());
                continue;
            }

            // Sort deterministically by signal name.
            std::sort(
                signals.begin(),
                signals.end(),
                [](RTLIL::Wire *a, RTLIL::Wire *b)
                {
                    return a->name.lt_by_name(b->name);
                }
            );

            // Build continuous debug bit space.
            RTLIL::SigSpec debug_bus;
            int total_width = 0;

            for (auto wire : signals)
            {
                std::string name = wire->name.str();

                log("Debug signal: %s [%d bits]\n",
                    name.c_str(), wire->width);

                debug_bus.append(RTLIL::SigSpec(wire));

                total_width += wire->width;
            }

            // 12-bit address space.
            if (total_width > 4096)
            {
                std::string name = module->name.str();

                log_error(
                    "Debug space in module %s exceeds 4096 bits.\n",
                    name.c_str()
                );
            }

            log("Total debug width: %d bits\n", total_width);

            // Create debug_sink instance.
            RTLIL::Cell *sink =
                module->addCell(NEW_ID, sink_type);

            // Set parameter WIDTH.
            sink->parameters[width_param] =
                RTLIL::Const(total_width, 32);

            // Set parameter BUS_WIDTH.
            sink->parameters[bus_width_param] =
                RTLIL::Const(32, 32);
            // make sure it is kept
            sink->attributes[KEEP_ATTR] = RTLIL::Const(1);
            // Connect debug bus.
            sink->setPort(debug_bits_port, debug_bus);
            // connect clock bus
            RTLIL::Wire *clk = design->top_module()->wire(RTLIL::escape_id("clk"));
            sink->setPort(clk_port, clk);

            std::string name = module->name.str();

            log("Created debug_sink in module %s.\n",
                name.c_str());
        }
    design->check();
    }
};

DebugCollectPass debug_collect;
DebugPreparePass debug_prepare_pass;
DebugConnectPass debug_connect_pass;
PRIVATE_NAMESPACE_END

