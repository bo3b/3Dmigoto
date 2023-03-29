#ifndef DECODE_H
#define DECODE_H

#include "structs.h"

Shader* DecodeDXBC(uint32_t* data);

//You don't need to call this directly because DecodeDXBC
//will call DecodeDX9BC if the shader looks
//like it is SM1/2/3.
Shader* DecodeDX9BC(const uint32_t* pui32Tokens);

void UpdateOperandReferences(Shader* psShader, Instruction* psInst);
const uint32_t* DecodeDeclaration(Shader* psShader, const uint32_t* pui32Token, Declaration* psDecl);
#endif
