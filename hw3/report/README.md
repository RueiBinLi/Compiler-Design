# hw3 report

|      |                 |
| ---: | :-------------- |
| Name | 李睿彬        |
|   ID | 314552050 |

## How much time did you spend on this project

> 15 hours.

## Project overview

1. Program Node
   1. Need to finish DeclNode, FunctionNode and CompoundStatementNode
   2. Finish visitChildNodes
   3. Modify Program, ProgramName, ProgramUnit in parser.y
2. Declaration Node
   1. Need to finish VariableNode
   2. Finish visitChildNodes
   3. Complete Declaration, Declarations, DeclarationList in parser.y
3. Variable Node
   1. Need to finish ConstantValueNode
   2. Finish visitChildNodes
   3. Modify AstDumper to print variable name and type
4. Contant Value Node
   1. This is terminal. No need to visit child.
   2. Modify AstDumper to print constant value
   3. Complete FormalArg, FormalArgs, FormalArgList and IdList in parser.y
   4. Use structure to store the information of IdList
5. Compound Statement Node
   1. DeclNode and CompoundStatementNode
   2. Finish visitChildNodes
6. Print Node
   1. Use expression node which is AstNode
   2. Finish visitChildNodes
   3. Complete the print in simple
7. Binary Operator Node
   1. AstNode for left and right operand
   2. Finish visitChildNodes
   3. Modify AstDumper to print operator
   4. Complete Expression, Expressions and ExpressionLisst in parser.y
   5. Remember to set the precedence of each operator
8. Unary Operator Node
   1. AstNode for the operand
   2. Finish visitChildNodes
   3. Modify AstDumper to print operator 
   4. Complete Expression in parser.y
9. Function Invocation Node
   1.  List for arguments by expression node
   2.  Finish visitChildNodes
   3.  Finish FunctionInvocation in parser.y
10. Variable Reference Node
    1.  List for indices by expression node
    2.  Finish visitChildNodes
    3.  Complete VariableReference in parser.y
11. Assignment Node
    1.  Variable Reference node for Lvalue mad expreesion node for the right value
    2.  Finish visitChileNodes
    3.  Complete assignment in simple in parser.y
12. Read Node
    1.  variable reference node for the read target
    2.  Finish visitChileNodes
    3.  Complete read in simple in parser.y
13. If Node
    1.  Expresion node for condition. Compound Statement Node for body and body of else.
    2.  Finish visitChileNodes
    3.  Complete Condition in parser.y
14. While Node
    1.  Expression node for condition,. Compound Statement node for body
    2.  Finish visitChileNodes
    3.  Complete While in parser.y
15. For Node
    1.  Declaration Node for Loop Variable Declaration. Assignment node for Initial statement. Constant value node for Condition. Compound Statement node for body
    2.  Finish visitChileNodes
    3.  Complete For in parser.y. We need to combine the input into different node to match the initial input type of ForNode
16. Return Node
    1.  Expreesion node for return value.
    2.  Finish visitChileNodes
    3.  Complete return in parser.y.

## What is the hardest you think in this project

1. To understand the flowchart of completing each node. There are three different markdown files to read. We need to read them detailed to understand how to finish each node.
2. Need to review OOP in this project.

## Feedback to T.A.s

> Not required, but bonus point may be given.
