#include "OTTransform.h"
#include "DocOpCodes.h"
#include <iostream>

namespace OT {

// Transform Insert operation against concurrent Insert
DocOp TransformInsertAgainstInsert(const DocOp& op, const DocOp& concurrent_op) {
    DocOp transformed = op;
    
    // If concurrent insert happened at or before our position, shift right
    if (concurrent_op.position <= op.position) {
        transformed.position = op.position + 1;
        //std::cout << "[OT] Insert@" << op.position << " transformed to Insert@" 
                  //<< transformed.position << " (concurrent insert at " << concurrent_op.position << ")" << std::endl;
    }
    // If concurrent insert happened after, no change needed
    
    return transformed;
}

// Transform Insert operation against concurrent Delete
DocOp TransformInsertAgainstDelete(const DocOp& op, const DocOp& concurrent_op) {
    DocOp transformed = op;
    
    // If concurrent delete happened before our position, shift left
    if (concurrent_op.position < op.position) {
        transformed.position = op.position - 1;
        //std::cout << "[OT] Insert@" << op.position << " transformed to Insert@" 
                  //<< transformed.position << " (concurrent delete at " << concurrent_op.position << ")" << std::endl;
    }
    // If concurrent delete happened at or after, no change needed
    
    return transformed;
}

// Transform Delete operation against concurrent Insert
DocOp TransformDeleteAgainstInsert(const DocOp& op, const DocOp& concurrent_op) {
    DocOp transformed = op;
    
    // If concurrent insert happened at or before our position, shift right
    if (concurrent_op.position <= op.position) {
        transformed.position = op.position + 1;
        //std::cout << "[OT] Delete@" << op.position << " transformed to Delete@" 
                  //<< transformed.position << " (concurrent insert at " << concurrent_op.position << ")" << std::endl;
    }
    // If concurrent insert happened after, no change needed
    
    return transformed;
}

// Transform Delete operation against concurrent Delete
DocOp TransformDeleteAgainstDelete(const DocOp& op, const DocOp& concurrent_op) {
    DocOp transformed = op;
    
    if (concurrent_op.position < op.position) {
        // Concurrent delete before us - shift left
        transformed.position = op.position - 1;
        //std::cout << "[OT] Delete@" << op.position << " transformed to Delete@" 
                  //<< transformed.position << " (concurrent delete at " << concurrent_op.position << ")" << std::endl;
    } else if (concurrent_op.position == op.position) {
        // Both deleting same position - mark as no-op by setting position to -1
        transformed.position = -1;
        //std::cout << "[OT] Delete@" << op.position << " transformed to NO-OP (concurrent delete at same position)" << std::endl;
    }
    // If concurrent delete after, no change needed
    
    return transformed;
}

// Main transform function - dispatches to specific transform based on operation types
DocOp Transform(const DocOp& op, const DocOp& concurrent_op) {
    // Both are inserts
    if (op.opcode == DOC_OP_INSERT && concurrent_op.opcode == DOC_OP_INSERT) {
        return TransformInsertAgainstInsert(op, concurrent_op);
    }
    // Op is insert, concurrent is delete
    else if (op.opcode == DOC_OP_INSERT && concurrent_op.opcode == DOC_OP_DELETE) {
        return TransformInsertAgainstDelete(op, concurrent_op);
    }
    // Op is delete, concurrent is insert
    else if (op.opcode == DOC_OP_DELETE && concurrent_op.opcode == DOC_OP_INSERT) {
        return TransformDeleteAgainstInsert(op, concurrent_op);
    }
    // Both are deletes
    else if (op.opcode == DOC_OP_DELETE && concurrent_op.opcode == DOC_OP_DELETE) {
        return TransformDeleteAgainstDelete(op, concurrent_op);
    }
    
    // Unknown operation type - return unchanged
    return op;
}

} // namespace OT

