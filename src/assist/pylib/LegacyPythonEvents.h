#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/DataFileName.h>

#include <filesystem>
#include <string>

namespace assist::pylib {

class LegacyPyFile final : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(LegacyPyFile, sofa::core::objectmodel::BaseObject);

    sofa::core::objectmodel::DataFileName d_filename;

    LegacyPyFile();
    void init() override;
    void handleEvent(sofa::core::objectmodel::Event* event) override;

private:
    void executeFile();
    std::filesystem::file_time_type m_lastWrite{};
};

class LegacyPyInit final : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(LegacyPyInit, sofa::core::objectmodel::BaseObject);

    sofa::core::objectmodel::Data<std::string> d_script;

    LegacyPyInit();
    void init() override;
};

class LegacyPyStepEvent final : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(LegacyPyStepEvent, sofa::core::objectmodel::BaseObject);

    sofa::core::objectmodel::Data<std::string> d_script;
    sofa::core::objectmodel::Data<bool> d_begin;
    sofa::core::objectmodel::Data<bool> d_end;

    LegacyPyStepEvent();
    void init() override;
    void handleEvent(sofa::core::objectmodel::Event* event) override;

private:
    void runScript();
};

class LegacyPyKeyEvent final : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(LegacyPyKeyEvent, sofa::core::objectmodel::BaseObject);

    sofa::core::objectmodel::Data<std::string> d_script;
    sofa::core::objectmodel::Data<std::string> d_keys;

    LegacyPyKeyEvent();
    void init() override;
    void handleEvent(sofa::core::objectmodel::Event* event) override;

private:
    void runScript();
};

} // namespace assist::pylib
