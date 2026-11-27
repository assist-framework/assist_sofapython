#include <assist/pylib/AssistPython.h>

#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <SofaPython3/PythonFactory.h>
#include <sofa/core/objectmodel/BaseComponent.h>


#include <SofaPython3/config.h>

#include <SofaPython3/PythonEnvironment.h>
using sofapython3::PythonEnvironment;

#include <SofaPython3/initModule.h>

#include <sofa/core/init.h>
#include <sofa/defaulttype/init.h>
#include <sofa/simulation/init.h>
#include <sofa/helper/init.h>
#include <sofa/simulation/graph/init.h>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace assist::pylib {

static PyObject * create_sofa_object(sofa::core::objectmodel::Base * object, PyWrapper::SPtr ) {
    try {
        auto obj = sofapython3::PythonFactory::toPython(object);
        if (obj) return obj.release().ptr();
    } catch (...) {}

    return nullptr;
}

static void initPlugin();
static const bool initPluginAtLoad = []() {
    initPlugin();
    return true;
}();
static void initPlugin(void) {

    const char * disabled=std::getenv("ASSIST_DISABLE_SOFAPYTHON3");
    if (disabled && std::string(disabled)=="1") return;

//    sofapython3::init();

//    sofa::helper::init();
//    sofa::defaulttype::init();
//    sofa::core::init();
//    sofa::simulation::core::init();
//    sofa::simulation::graph::init();

    const std::filesystem::path assistLibDir(
        core::helper::PluginRepository::getLibDirPath());
    const std::string assistPrefix=assistLibDir.parent_path().string();
#ifdef _WIN32
    if (std::getenv("SOFA_ROOT") == nullptr)
        _putenv_s("SOFA_ROOT", assistPrefix.c_str());
#else
    setenv("SOFA_ROOT", assistPrefix.c_str(), 0);
#endif

    PythonEnvironment::Init();
    PythonEnvironment::addPluginManagerCallback();

    PyImport_ImportModule("Sofa");

    PyWrapperCreatorFactory::add<sofa::core::objectmodel::Base>(&create_sofa_object);
}

}
