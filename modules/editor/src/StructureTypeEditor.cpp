#include "td/editor/StructureTypeEditor.h"

#include "td/validation/StructureTypeValidator.h"

namespace td::editor {

td::core::Result<td::defs::StructureType> StructureTypeEditor::build() const {

    const td::defs::GameProject empty;
    const td::validation::ValidationContext ctx(empty, knownMechanics_);
    const td::core::DiagnosticList problems = td::validation::StructureTypeValidator().validate(draft_, ctx);
    if (problems.hasErrors())
        return td::core::Result<td::defs::StructureType>::failure(problems.errors().front());
    return td::core::Result<td::defs::StructureType>::success(draft_);
}

td::core::Result<void> StructureTypeEditor::publish(td::defs::GameProject& project) const {
    const auto built = build();
    if (!built.isOk()) return td::core::Result<void>::failure(built.error());
    if (project.structures().contains(draft_.id())) return project.replaceStructure(built.value());
    return project.addStructure(built.value());
}

}
