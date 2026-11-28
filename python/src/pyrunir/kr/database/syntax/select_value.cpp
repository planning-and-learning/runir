#include "bindings.hpp"
#include "pyrunir/kr/dl/conversions.hpp"
#include "pyrunir/module.hpp"

namespace runir::kr::database
{
void bind_query_select_value(nb::module_& m, QueryRepositoryBinding& repository) { bind_query_operation<QuerySelectValueTag>(m, repository); }

}  // namespace runir::kr::database
