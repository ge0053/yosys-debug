
#include "kernel/yosys.h"
#include <algorithm>

USING_YOSYS_NAMESPACE
PRIVATE_NAMESPACE_BEGIN

struct DebugCollectPass : public Pass
{
    DebugCollectPass()
        : Pass("debug_collect",
               "Collect mark_debug signals into debug_sink")
    {}

    void execute(std::vector<std::string> args,
                 Design *design) override
    {
        log_header(design, "Executing DEBUG_COLLECT pass.\n");

        for (auto module : design->selected_modules())
        {
            // Collect marked wires.
            std::vector<RTLIL::Wire *> signals;

            for (auto wire : module->wires())
            {
              RTLIL::IdString mark_debug("mark_debug");
                if (!wire->attributes.count(mark_debug))
                    continue;

                auto value =
                    wire->get_string_attribute(mark_debug);

                if (value != "true")
                    continue;

                signals.push_back(wire);
            }

            // Deterministic ordering.
            std::sort(signals.begin(), signals.end(),
                [](RTLIL::Wire *a, RTLIL::Wire *b) {
                    return a->name.str() < b->name.str();
                });

            if (signals.empty())
                continue;

            // Build continuous bit space.
            RTLIL::SigSpec debug_bits;
            int total_width = 0;

            for (auto wire : signals)
            {
                log("Debug signal: %s [%d bits]\n",
                    log_id(wire->name), wire->width);

                debug_bits.append(RTLIL::SigSpec(wire));
                total_width += wire->width;
            }

            if (total_width > 4096)
                log_error("Debug space exceeds 4096 bits.\n");

            // Create debug sink.
            auto sink = module->addCell(
                NEW_ID, ID(debug_sink));

            sink->parameters[ID::WIDTH] =
                RTLIL::Const(total_width, 32);

            sink->setPort(
                RTLIL::IdString("debug_bits"),
                debug_bits);

            log("Created debug_sink with %d bits.\n",
                total_width);
        }
    }
};

DebugCollectPass debug_collect;

PRIVATE_NAMESPACE_END

