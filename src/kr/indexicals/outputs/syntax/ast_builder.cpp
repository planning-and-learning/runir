// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/indexicals/outputs/syntax/ast_builder.hpp"

#include "kr/features/syntax/ast_builder.hpp"
#include "runir/kr/indexicals/outputs/syntax/feature_builder.hpp"

#include <boost/variant/apply_visitor.hpp>
#include <string>

namespace runir::kr::indexicals::outputs
{
namespace
{
using runir::kr::features::AstContext;

/// The declaration a reference names, by position or by name.
template<runir::kr::features::FeatureTag FeatureTag>
runir::kr::features::FeatureView<FeatureTag>
resolve(const ast::Reference& reference, const runir::kr::features::Declarations<FeatureTag>& declarations, const std::string& kind, const AstContext& context)
{
    return boost::apply_visitor(
        [&]<typename Concrete>(const Concrete& concrete) -> runir::kr::features::FeatureView<FeatureTag>
        {
            if constexpr (std::same_as<Concrete, runir::kr::features::ast::NumericReference>)
            {
                if (concrete.value >= declarations.size())
                    context.diagnostics.throw_at(concrete, runir::kr::UndefinedSymbolError(kind, std::to_string(concrete.value)));
                return context.repository.view(declarations[concrete.value].feature);
            }
            else
            {
                for (const auto& declaration : declarations)
                    if (declaration.name == concrete.text)
                        return context.repository.view(declaration.feature);
                context.diagnostics.throw_at(concrete, runir::kr::UndefinedSymbolError(kind, concrete.text));
            }
        },
        reference.get());
}

}  // namespace

runir::kr::features::FeatureView<runir::kr::features::RelationTag> build_feature(const ast::Register& node, const AstContext& context)
{ return resolve(node.reference, context.names.registers, "register", context); }

template<runir::kr::features::FeatureTag Category>
runir::kr::features::FeatureView<Category> build_feature(const ast::Argument<Category>& node, const AstContext& context)
{
    const auto& names = context.names;
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
        return resolve(node.reference, names.relation_arguments, "relation argument", context);
    else if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
        return resolve(node.reference, names.boolean_arguments, "boolean argument", context);
    else
        return resolve(node.reference, names.numerical_arguments, "numerical argument", context);
}

template<runir::kr::features::FeatureTag FeatureTag, typename Reference>
runir::kr::features::FeatureView<FeatureTag>
intern_feature(urd::index<Reference> reference, runir::kr::features::Repository& repository, runir::kr::features::LanguageBuilders& builders)
{
    auto data = checkout<ConcreteFeature<FeatureTag>>(builders.indexicals);
    data->reference = reference;
    const auto concrete = repository.get<Repository>().insert(*data, builders.indexicals).first;
    return runir::kr::features::intern_concrete_feature<FeatureTag>(concrete, "", repository, builders.features);
}

template runir::kr::features::FeatureView<runir::kr::features::RelationTag> build_feature(const ast::Argument<runir::kr::features::RelationTag>&,
                                                                                          const AstContext&);
template runir::kr::features::FeatureView<runir::kr::features::BooleanTag> build_feature(const ast::Argument<runir::kr::features::BooleanTag>&,
                                                                                         const AstContext&);
template runir::kr::features::FeatureView<runir::kr::features::NumericalTag> build_feature(const ast::Argument<runir::kr::features::NumericalTag>&,
                                                                                           const AstContext&);

template runir::kr::features::FeatureView<runir::kr::features::RelationTag>
intern_feature(urd::index<Register>, runir::kr::features::Repository&, runir::kr::features::LanguageBuilders&);
template runir::kr::features::FeatureView<runir::kr::features::RelationTag>
intern_feature(urd::index<Argument<runir::kr::features::RelationTag>>, runir::kr::features::Repository&, runir::kr::features::LanguageBuilders&);
template runir::kr::features::FeatureView<runir::kr::features::BooleanTag>
intern_feature(urd::index<Argument<runir::kr::features::BooleanTag>>, runir::kr::features::Repository&, runir::kr::features::LanguageBuilders&);
template runir::kr::features::FeatureView<runir::kr::features::NumericalTag>
intern_feature(urd::index<Argument<runir::kr::features::NumericalTag>>, runir::kr::features::Repository&, runir::kr::features::LanguageBuilders&);
}  // namespace runir::kr::indexicals::outputs
