#ifndef __OT_TRANSFORM_H__
#define __OT_TRANSFORM_H__

#include "Messages.h"

// Operational Transformation utilities for conflict resolution
namespace OT {
    
    // Transform operation 'op' against concurrent operation 'concurrent_op'
    // Returns the transformed operation that should be applied
    DocOp TransformInsertAgainstInsert(const DocOp& op, const DocOp& concurrent_op);
    DocOp TransformInsertAgainstDelete(const DocOp& op, const DocOp& concurrent_op);
    DocOp TransformDeleteAgainstInsert(const DocOp& op, const DocOp& concurrent_op);
    DocOp TransformDeleteAgainstDelete(const DocOp& op, const DocOp& concurrent_op);
    
    // Main transform function - determines which specific transform to apply
    DocOp Transform(const DocOp& op, const DocOp& concurrent_op);
    
} // namespace OT

#endif // __OT_TRANSFORM_H__

