#pragma once

#include <CodeGenerator/Core/Workflow/GenerationResult.h>
#include <CodeGenerator/Core/Workflow/GenerationSettings.h>
#include <CodeGenerator/View/Gui/GuiLogHandler.h>
#include <QObject>
#include <QThread>
#include <memory>

namespace CodeGenerator::View::Gui
{

    /** Runs the @ref Core::Workflow::GenerationWorkflow in its own thread, so the window stays
     *  usable. */
    class GenerationTask : public QObject
    {
        Q_OBJECT
    public:
        /** @param logHandler receives all messages and has to live longer than the task. */
        explicit GenerationTask(GuiLogHandler * logHandler, QObject * parent = nullptr);
        GenerationTask(const GenerationTask & other) = delete;
        /** Waits for the end of the generation, it cannot be stopped. */
        ~GenerationTask() override;
        /** */
        GenerationTask & operator = (const GenerationTask & other) = delete;
        /** Only to be called if no generation is running. */
        void start(const Core::Workflow::GenerationSettings & settings);
    signals:
        /** The error is already logged. */
        void failed();
        /** */
        void succeeded(std::shared_ptr<const CodeGenerator::Core::Workflow::GenerationResult> result);
    private:
        GuiLogHandler * _logHandler;
        std::unique_ptr<QThread> _thread;

        /** Runs in the other thread. */
        void generate(const Core::Workflow::GenerationSettings & settings);
        /** */
        void waitForThread();
    };

}
