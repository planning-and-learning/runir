#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

namespace runir::kr::database
{
void bind_query_semijoin(nb::module_& m, QueryRepositoryBinding& repository) { bind_query_operation<QuerySemijoinTag>(m, repository); }

}  // namespace runir::kr::database
