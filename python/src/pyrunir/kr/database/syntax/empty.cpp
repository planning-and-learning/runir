#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

namespace runir::kr::database
{
void bind_query_empty(nb::module_& m, QueryRepositoryBinding& repository) { bind_query_operation<QueryEmptyTag>(m, repository); }

}  // namespace runir::kr::database
