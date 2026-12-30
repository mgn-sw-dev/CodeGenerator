#include <CodeGenerator/Core/Workflow/GenerationWorkflow.h>
#include <CodeGenerator/View/Gui/GenerationTask.h>
#include <exception>
#include <string>

using namespace CodeGenerator::Core::Workflow;
using namespace std;

namespace CodeGenerator::View::Gui
{
	GenerationTask::GenerationTask(GuiLogHandler * logHandler, QObject * parent)
		: QObject(parent)
		, _logHandler(logHandler)
		, _thread()
	{
	}

	GenerationTask::~GenerationTask()
	{
		this->waitForThread();
	}

	void GenerationTask::generate(const GenerationSettings & settings)
	{
		GenerationWorkflow workflow;
		workflow.setLogHandler(this->_logHandler);
		try
		{
			const shared_ptr<const GenerationResult> result = make_shared<GenerationResult>(workflow.generate(settings));
			emit this->succeeded(result);
		}
		catch (const exception & error)
		{
			this->_logHandler->logError("CodeGenerator: " + string(error.what()));
			emit this->failed();
		}
	}

	void GenerationTask::start(const GenerationSettings & settings)
	{
		this->waitForThread();
		this->_thread.reset(QThread::create([this, settings]()
		{
			this->generate(settings);
		}));
		this->_thread->start();
	}

	void GenerationTask::waitForThread()
	{
		if (this->_thread != nullptr)
		{
			this->_thread->wait();
		}
	}

}
