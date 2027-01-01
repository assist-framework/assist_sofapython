#include <assist/pylib/LegacyPythonEvents.h>

#include <SofaPython3/PythonEnvironment.h>
#include <SofaPython3/PythonFactory.h>
#include <pybind11/eval.h>
#include <pybind11/pybind11.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/KeypressedEvent.h>
#include <sofa/helper/logging/Messaging.h>
#include <sofa/simulation/AnimateBeginEvent.h>
#include <sofa/simulation/AnimateEndEvent.h>
#include <sofa/simulation/Node.h>

#include <system_error>

namespace py = pybind11;

namespace assist::pylib {

namespace {

void installLegacyModule(sofa::core::objectmodel::BaseContext* context)
{
    sofapython3::PythonEnvironment::Init();
    sofapython3::PythonEnvironment::gil lock;

    py::module_::import("Sofa.Core");
    py::dict modules = py::module_::import("sys").attr("modules");
    if (modules.contains("libsofaTerminal"))
        return;

    auto* root = dynamic_cast<sofa::simulation::Node*>(context->getRootContext());
    py::object moduleType = py::module_::import("types").attr("ModuleType");
    py::object module = moduleType("libsofaTerminal");
    module.attr("root") = py::cpp_function([root]() {
        return sofapython3::PythonFactory::toPython(root);
    });
    modules["libsofaTerminal"] = module;
}

void executeStatement(sofa::core::objectmodel::BaseObject* owner, const std::string& statement)
{
    if (statement.empty())
        return;

    try {
        installLegacyModule(owner->getContext());
        sofapython3::PythonEnvironment::gil lock;
        py::dict globals = py::module_::import("__main__").attr("__dict__");
        py::eval<py::eval_statements>(statement, globals, globals);
    } catch (const py::error_already_set& error) {
        msg_error(owner) << "Legacy Python statement failed: " << error.what();
    }
}

} // namespace

LegacyPyFile::LegacyPyFile()
    : d_filename(initData(&d_filename, "filename", "Python script file"))
{
    f_listening.setValue(true);
}

void LegacyPyFile::init()
{
    installLegacyModule(getContext());
    executeFile();
}

void LegacyPyFile::handleEvent(sofa::core::objectmodel::Event* event)
{
    if (!dynamic_cast<sofa::simulation::AnimateBeginEvent*>(event))
        return;

    const std::filesystem::path path(d_filename.getFullPath());
    std::error_code error;
    const auto writeTime = std::filesystem::last_write_time(path, error);
    if (!error && writeTime != m_lastWrite)
        executeFile();
}

void LegacyPyFile::executeFile()
{
    const std::filesystem::path path(d_filename.getFullPath());
    if (path.empty())
        return;

    try {
        installLegacyModule(getContext());
        sofapython3::PythonEnvironment::gil lock;
        py::dict globals = py::module_::import("__main__").attr("__dict__");
        py::eval_file(path.string(), globals, globals);

        std::error_code error;
        const auto writeTime = std::filesystem::last_write_time(path, error);
        if (!error)
            m_lastWrite = writeTime;
    } catch (const py::error_already_set& error) {
        msg_error(this) << "Legacy Python file failed: " << path << ": " << error.what();
    }
}

LegacyPyInit::LegacyPyInit()
    : d_script(initData(&d_script, "script", "Python statement executed during initialization"))
{
}

void LegacyPyInit::init()
{
    executeStatement(this, d_script.getValue());
}

LegacyPyStepEvent::LegacyPyStepEvent()
    : d_script(initData(&d_script, "script", "Python statement executed on a simulation step"))
    , d_begin(initData(&d_begin, true, "begin", "Execute at AnimateBegin"))
    , d_end(initData(&d_end, true, "end", "Execute at AnimateEnd"))
{
    f_listening.setValue(true);
}

void LegacyPyStepEvent::init()
{
    installLegacyModule(getContext());
}

void LegacyPyStepEvent::handleEvent(sofa::core::objectmodel::Event* event)
{
    if ((d_begin.getValue() && dynamic_cast<sofa::simulation::AnimateBeginEvent*>(event))
        || (d_end.getValue() && dynamic_cast<sofa::simulation::AnimateEndEvent*>(event)))
        runScript();
}

void LegacyPyStepEvent::runScript()
{
    executeStatement(this, d_script.getValue());
}

LegacyPyKeyEvent::LegacyPyKeyEvent()
    : d_script(initData(&d_script, "script", "Python statement executed on a key press"))
    , d_keys(initData(&d_keys, "keys", "Keys that trigger the statement"))
{
    f_listening.setValue(true);
}

void LegacyPyKeyEvent::init()
{
    installLegacyModule(getContext());
}

void LegacyPyKeyEvent::handleEvent(sofa::core::objectmodel::Event* event)
{
    const auto* keyEvent = dynamic_cast<sofa::core::objectmodel::KeypressedEvent*>(event);
    if (keyEvent && d_keys.getValue().find(keyEvent->getKey()) != std::string::npos)
        runScript();
}

void LegacyPyKeyEvent::runScript()
{
    executeStatement(this, d_script.getValue());
}

[[maybe_unused]] const bool legacyPythonEventsRegistered = [] {
    sofa::core::ObjectRegistrationData fileRegistration(
        "Python file loader backed by SofaPython3");
    fileRegistration.add<LegacyPyFile>(true).addAlias("PyFile");
    sofa::core::ObjectFactory::getInstance()->registerObjects(fileRegistration);

    sofa::core::ObjectRegistrationData initRegistration(
        "Python initialization callback backed by SofaPython3");
    initRegistration.add<LegacyPyInit>(true).addAlias("PyInit");
    sofa::core::ObjectFactory::getInstance()->registerObjects(initRegistration);

    sofa::core::ObjectRegistrationData stepRegistration(
        "Python simulation-step callback backed by SofaPython3");
    stepRegistration.add<LegacyPyStepEvent>(true).addAlias("PyStepEvent");
    sofa::core::ObjectFactory::getInstance()->registerObjects(stepRegistration);

    sofa::core::ObjectRegistrationData keyRegistration(
        "Python key callback backed by SofaPython3");
    keyRegistration.add<LegacyPyKeyEvent>(true).addAlias("PyKeyEvent");
    sofa::core::ObjectFactory::getInstance()->registerObjects(keyRegistration);
    return true;
}();

} // namespace assist::pylib
