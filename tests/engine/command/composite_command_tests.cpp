#include "command/compose/composite.hpp"
#include "command/compose/transaction.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/history.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <cstring>
#include <memory>
#include <utility>
#include <vector>

#include "command_test_helpers.hpp"

namespace delta::grfx::command {
    namespace {

        TEST_CASE("composite command executes in order and undoes in reverse order") {
            scene::World   world;
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            std::vector<int> events;

            auto command = std::make_unique<CompositeCommand>("Composite");
            command->addCommand(std::make_unique<test::RecordingCommand>(events, 1));
            command->addCommand(std::make_unique<test::RecordingCommand>(events, 2));

            CommandHistory history;
            CHECK(hasFlag(history.execute(std::move(command), context), CommandChangeFlags::Selection));
            CHECK(events.size() == 2);
            if (events.size() >= 2) {
                CHECK(events[0] == 1);
                CHECK(events[1] == 2);
            }

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Selection));
            CHECK(events.size() == 4);
            if (events.size() >= 4) {
                CHECK(events[2] == -2);
                CHECK(events[3] == -1);
            }
        }

        TEST_CASE("transaction builder returns null for empty transactions") {
            CommandTransactionBuilder builder{"Empty"};

            CHECK(builder.empty());
            CHECK(builder.build() == nullptr);
        }

        TEST_CASE("transaction builder builds a single undo step") {
            scene::World   world;
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            std::vector<int> events;

            CommandTransactionBuilder builder{"Transaction"};
            builder.addCommand(std::make_unique<test::RecordingCommand>(events, 3));
            builder.addCommand(std::make_unique<test::RecordingCommand>(events, 4));

            CommandHistory history;
            CHECK(hasFlag(history.execute(builder.build(), context), CommandChangeFlags::Selection));
            CHECK(std::strcmp(history.undoName().data(), "Transaction") == 0);
            CHECK(history.canUndo());
            CHECK_FALSE(history.canRedo());

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Selection));
            CHECK(events.size() == 4);
            if (events.size() >= 4) {
                CHECK(events[0] == 3);
                CHECK(events[1] == 4);
                CHECK(events[2] == -4);
                CHECK(events[3] == -3);
            }
        }

    } // namespace
} // namespace delta::grfx::command
