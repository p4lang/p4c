/*
Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#include "absl/strings/substitute.h"
#include "constantTypeSubstitution.h"
#include "typeChecker.h"

namespace P4 {

using namespace literals;

const IR::Node *TypeInferenceBase::postorder(const IR::P4Table *table) {
    currentActionList = nullptr;
    if (done()) return table;
    auto type = new IR::Type_Table(table);
    setType(getOriginal(), type);
    setType(table, type);
    return table;
}

bool TypeInferenceBase::checkParameters(const IR::ParameterList *paramList, bool forbidModules,
                                        bool forbidPackage) const {
    for (auto p : paramList->parameters) {
        auto type = getType(p);
        if (type == nullptr) return false;
        if (auto ts = type->to<IR::Type_SpecializedCanonical>()) type = ts->baseType;
        if (forbidPackage && type->is<IR::Type_Package>()) {
            typeError("%1%: parameter cannot be a package", p);
            return false;
        }
        if (p->direction != IR::Direction::None &&
            (type->is<IR::Type_Extern>() || type->is<IR::Type_String>())) {
            typeError("%1%: a parameter with type %2% cannot have a direction", p, type);
            return false;
        }
        if ((forbidModules || p->direction != IR::Direction::None) &&
            (type->is<IR::Type_Parser>() || type->is<IR::Type_Control>() ||
             type->is<IR::P4Parser>() || type->is<IR::P4Control>())) {
            typeError("%1%: parameter cannot have type %2%", p, type);
            return false;
        }
        const IR::IApply *applyType = nullptr;
        const char *kindName = nullptr;
        if (auto parserType = type->to<IR::Type_Parser>()) {
            applyType = parserType;
            kindName = "parser";
        } else if (auto controlType = type->to<IR::Type_Control>()) {
            applyType = controlType;
            kindName = "control";
        }
        if (applyType != nullptr) {
            for (auto param : applyType->getApplyParameters()->parameters) {
                if (param->defaultValue != nullptr) {
                    typeError(
                        "%1%: %2% type declarations cannot have parameters "
                        "with default values",
                        param, kindName);
                    return false;
                }
            }
        }
    }
    return true;
}

IR::Ptr<IR::ParameterList> TypeInferenceBase::canonicalizeParameters(
    const IR::ParameterList *params) {
    if (params == nullptr) return params;

    bool changes = false;
    IR::IndexedVector<IR::Parameter> vec;
    for (auto p : params->getEnumerator()) {
        auto paramType = getTypeType(p->type);
        if (paramType == nullptr) return nullptr;
        BUG_CHECK(!paramType->is<IR::Type_Type>(), "%1%: Unexpected parameter type", paramType);
        if (paramType != p->type) {
            p = new IR::Parameter(p->srcInfo, p->name, p->annotations, p->direction, paramType,
                                  p->defaultValue);
            changes = true;
        }
        setType(p, paramType);
        vec.push_back(p);
    }

    if (changes) params = new IR::ParameterList(params->srcInfo, std::move(vec));

    return params;
}

const IR::Node *TypeInferenceBase::postorder(const IR::P4Action *action) {
    if (done()) return action;
    auto pl = canonicalizeParameters(action->parameters);
    if (pl == nullptr) return action;
    if (!checkParameters(action->parameters, forbidModules, forbidPackages)) return action;
    auto type = new IR::Type_Action(new IR::TypeParameters(), nullptr, pl);

    bool foundDirectionless = false;
    for (auto p : action->parameters->parameters) {
        auto ptype = getType(p);
        BUG_CHECK(ptype, "%1%: parameter type missing when it was found previously", p);
        if (ptype->is<IR::Type_Extern>())
            typeError("%1%: Action parameters cannot have extern types", p->type);
        if (p->direction == IR::Direction::None)
            foundDirectionless = true;
        else if (foundDirectionless)
            typeError("%1%: direction-less action parameters have to be at the end", p);
    }
    setType(getOriginal(), type);
    setType(action, type);
    return action;
}

const IR::Node *TypeInferenceBase::postorder(const IR::Declaration_Variable *decl) {
    if (done()) return decl;
    auto type = getTypeType(decl->type);
    if (type == nullptr) return decl;

    if (const IR::IMayBeGenericType *gt = type->to<IR::IMayBeGenericType>()) {
        // Check that there are no unbound type parameters
        if (!gt->getTypeParameters()->empty()) {
            typeError("Unspecified type parameters for %1% in %2%", gt, decl);
            return decl;
        }
    }

    const IR::Type *baseType = type;
    if (auto sc = type->to<IR::Type_SpecializedCanonical>()) baseType = sc->baseType;
    if (baseType->is<IR::IContainer>() || baseType->is<IR::Type_Extern>() ||
        baseType->is<IR::Type_Parser>() || baseType->is<IR::Type_Control>()) {
        typeError("%1%: cannot declare variables of type '%2%' (consider using an instantiation)",
                  decl, type);
        return decl;
    }

    if (type->is<IR::Type_String>() || type->is<IR::Type_InfInt>()) {
        typeError("%1%: Cannot declare variables with type %2%", decl, type);
        return decl;
    }

    auto orig = getOriginal<IR::Declaration_Variable>();
    if (decl->initializer != nullptr) {
        auto init = assignment(decl, type, decl->initializer);
        if (decl->initializer != init) {
            auto declType = type->getP4Type();
            decl = new IR::Declaration_Variable(decl->srcInfo, decl->name, decl->annotations,
                                                declType, init);
            LOG2("Created new declaration " << decl);
        }
    }
    setType(decl, type);
    setType(orig, type);
    return decl;
}

const IR::Node *TypeInferenceBase::postorder(const IR::Declaration_Constant *decl) {
    if (done()) return decl;
    auto type = getTypeType(decl->type);
    if (type == nullptr) return decl;

    if (type->is<IR::Type_Extern>()) {
        typeError("%1%: Cannot declare constants of extern types", decl->name);
        return decl;
    }

    // A don't care type can only be used where a bound type variable could be written,
    // which is never the case for the type of a constant.
    bool hasDontcare = false;
    forAllMatching<IR::Type_Dontcare>(
        type, [&hasDontcare](const IR::Type_Dontcare *) { hasDontcare = true; });
    if (hasDontcare) {
        typeError("%1%: Cannot declare constants of a type that contains '_'", decl->type);
        // Keep the declared type so that uses of the constant do not report more errors.
        setType(decl, type);
        setType(getOriginal<IR::Declaration_Constant>(), type);
        return decl;
    }

    if (!isCompileTimeConstant(decl->initializer))
        typeError("%1%: Cannot evaluate initializer to a compile-time constant", decl->initializer);
    auto orig = getOriginal<IR::Declaration_Constant>();
    auto newInit = assignment(decl, type, decl->initializer);
    if (newInit != decl->initializer)
        decl = new IR::Declaration_Constant(decl->srcInfo, decl->name, decl->annotations,
                                            decl->type, newInit);
    setType(decl, type);
    setType(orig, type);
    return decl;
}

// Return true on success
bool TypeInferenceBase::checkAbstractMethods(const IR::Declaration_Instance *inst,
                                             const IR::Type_Extern *type) {
    // Make a list of the abstract methods
    string_map<const IR::Method *> virt;
    for (auto m : type->methods) {
        if (m->isAbstract) {
            auto [it, inserted] = virt.emplace(m->name, m);
            if (!inserted)
                P4::error(ErrorType::ERR_DUPLICATE,
                          "%1%: duplicated name (%2% is previous instance)", m->name, it->second);
        }
    }
    if (virt.size() == 0 && inst->initializer == nullptr) return true;
    if (virt.size() == 0 && inst->initializer != nullptr) {
        typeError("%1%: instance initializers for extern without abstract methods",
                  inst->initializer);
        return false;
    } else if (virt.size() != 0 && inst->initializer == nullptr) {
        typeError("%1%: must declare abstract methods for %2%", inst, type);
        return false;
    }

    for (auto d : inst->initializer->components) {
        if (auto *func = d->to<IR::Function>()) {
            LOG2("Type checking " << func);
            if (func->type->typeParameters->size() != 0) {
                typeError("%1%: abstract method implementations cannot be generic", func);
                return false;
            }
            auto ftype = getType(func);
            if (virt.find(func->name.name) == virt.end()) {
                typeError("%1%: no matching abstract method in %2%", func, type);
                return false;
            }
            auto meth = virt[func->name.name];
            auto methtype = getType(meth);
            virt.erase(func->name.name);
            auto tvs =
                unify(inst, methtype, ftype, "Method '%1%' does not have the expected type '%2%'",
                      {func, methtype});
            if (tvs == nullptr) return false;
            for (auto tv : methtype->checkedTo<IR::Type_MethodBase>()->typeParameters->parameters) {
                if (tvs->containsKey(tv)) {
                    typeError("%1%: cannot implement generic abstract method %2%", func, meth);
                    return false;
                }
            }
            BUG_CHECK(errorCount() > 0 || tvs->isIdentity(), "%1%: expected no type variables",
                      tvs.get());
        }
    }
    bool rv = true;
    for (const auto &vm : virt) {
        if (!vm.second->hasAnnotation(IR::Annotation::optionalAnnotation)) {
            typeError("%1%: %2% abstract method not implemented", inst, vm.second);
            rv = false;
        }
    }
    return rv;
}

static const IR::Type *relayerArrayType(const IR::Type *base, const IR::Type_Array *arr) {
    if (auto *nest = arr->elementType->to<IR::Type_Array>()) base = relayerArrayType(base, nest);
    return new IR::Type_Array(base, arr->size);
}

template <class Node>
TypeInferenceBase::PreorderResult TypeInferenceBase::preorderDeclarationInstanceImpl(Node *decl) {
    // We need to control the order of the type-checking: we want to do first
    // the declaration, and then typecheck the initializer if present.
    if (done()) return {decl, false};
    visit(decl->type, "type");
    visit(decl->arguments, "arguments");
    visit(decl->annotations, "annotations");
    visit(decl->properties, "properties");

    auto type = getTypeType(decl->type);
    if (type == nullptr) {
        return {decl, true};
    }
    auto orig = getOriginal<IR::Declaration_Instance>();

    auto *arrayType = type->template to<IR::Type_Array>();
    while (auto *at = type->template to<IR::Type_Array>()) type = at->elementType;
    auto simpleType = type;
    if (auto *sc = type->template to<IR::Type_SpecializedCanonical>()) simpleType = sc->substituted;

    IR::Declaration_Instance *cloned = nullptr;
    if (auto et = simpleType->template to<IR::Type_Extern>()) {
        auto [newType, newArgs] = checkExternConstructor(decl, et, decl->arguments);
        if (newArgs == nullptr) {
            return {decl, true};
        }
        // type can be Type_Extern or Type_SpecializedCanonical.  If it is already
        // specialized, the type arguments were specified explicitly.
        // Otherwise, we use the type received from checkExternConstructor, which
        // has substituted the type variables with fresh ones.
        if (type->template is<IR::Type_Extern>()) type = newType;
        // If the type arguments of a generic extern were inferred from the constructor arguments,
        // the abstract methods have to be checked against the extern type specialized with them,
        // and not against the generic declaration.
        if (auto *sc = type->template to<IR::Type_SpecializedCanonical>()) {
            if (auto *specialized = sc->substituted->template to<IR::Type_Extern>())
                et = specialized;
        }
        if (arrayType) type = relayerArrayType(type, arrayType);
        setType(orig, type);
        setType(decl, type);

        // These two checks will need the decl type to be already known
        if (decl->initializer != nullptr) visit(decl->initializer);

        if (!checkAbstractMethods(decl, et)) {
            return {decl, true};
        }

        if (newArgs != decl->arguments) {
            cloned = cloned ? cloned : decl->clone();
            cloned->arguments = newArgs;
            decl = cloned;

            setType(decl, type);
        }
    } else if (simpleType->template is<IR::IContainer>()) {
        if (arrayType) {
            typeError("%1%: can't create arrays of %2%", decl, simpleType);
            return {decl, true};
        }
        if (decl->initializer != nullptr) {
            typeError("%1%: initializers only allowed for extern instances", decl->initializer);
            return {decl, true};
        }
        if (!simpleType->template is<IR::Type_Package>() && !isInContext<IR::IContainer>()) {
            P4::error(ErrorType::ERR_INVALID, "%1%: cannot instantiate at top-level", decl);
            return {decl, false};
        }
        auto [newType, newArgs] = containerInstantiation(decl, decl->arguments,
                                                         simpleType->template to<IR::IContainer>());
        if (newType == nullptr || newArgs == nullptr) {
            return {decl, true};
        }
        learn(newType, this, getChildContext());
        if (newArgs != decl->arguments) {
            cloned = cloned ? cloned : decl->clone();
            cloned->arguments = newArgs;
            decl = cloned;
        }

        setType(decl, newType);
        setType(orig, newType);
    } else {
        typeError("%1%: cannot allocate objects of type %2%", decl, type);
    }
    return {decl, true};
}

TypeInferenceBase::PreorderResult TypeInferenceBase::preorder(IR::Declaration_Instance *decl) {
    return preorderDeclarationInstanceImpl(decl);
}

TypeInferenceBase::PreorderResult TypeInferenceBase::preorder(
    const IR::Declaration_Instance *decl) {
    return preorderDeclarationInstanceImpl(decl);
}

template <class Node>
TypeInferenceBase::PreorderResult TypeInferenceBase::preorderFunctionImpl(Node *function) {
    if (done()) return {function, false};

    visit(function->annotations, "annotations");
    visit(function->type, "type");
    auto type = getTypeType(function->type);
    if (type == nullptr) return {function, false};
    setType(getOriginal(), type);
    setType(function, type);
    visit(function->body, "body");

    return {function, true};
}

TypeInferenceBase::PreorderResult TypeInferenceBase::preorder(IR::Function *function) {
    return preorderFunctionImpl(function);
}

TypeInferenceBase::PreorderResult TypeInferenceBase::preorder(const IR::Function *function) {
    return preorderFunctionImpl(function);
}

const IR::Node *TypeInferenceBase::postorder(const IR::Method *method) {
    if (done()) return method;
    auto type = getTypeType(method->type);
    if (type == nullptr) return method;
    if (auto mtype = type->to<IR::Type_Method>()) {
        if (mtype->returnType) {
            if (auto gen = mtype->returnType->to<IR::IMayBeGenericType>()) {
                if (gen->getTypeParameters()->size() != 0) {
                    typeError("%1%: no type parameters supplied for return generic type",
                              method->type->returnType);
                    return method;
                }
            }
        }
    }
    setType(getOriginal(), type);
    setType(method, type);
    return method;
}

/// get size int bits required to represent given constant
static int getConstantsRepresentationSize(big_int val, bool isSigned) {
    if (val < 0) {
        val = -val;
    }
    int cnt = 0;
    while (val > 0) {
        ++cnt;
        val >>= 1;
    }
    return cnt + int(isSigned);
}

/// Check if the value initializer fits into the underlying enum type. Emits error and returns false
/// if it does not fit. Returns true if it fits.
static bool checkEnumValueInitializer(const IR::Type_Bits *type, const IR::Expression *initializer,
                                      const IR::Type_SerEnum *serEnum,
                                      const IR::SerEnumMember *member) {
    // validate the constant fits -- non-fitting enum constants should produce error
    if (const auto *constant = initializer->to<IR::Constant>()) {
        // signed values are two's complement, so [-2^(n-1)..2^(n-1)-1]
        big_int low = type->isSigned ? -(big_int(1) << type->size - 1) : big_int(0);
        big_int high = (big_int(1) << (type->isSigned ? type->size - 1 : type->size)) - 1;

        if (constant->value < low || constant->value > high) {
            int required = getConstantsRepresentationSize(constant->value, type->isSigned);
            std::string extraMsg;
            if (!type->isSigned && constant->value < low) {
                extraMsg = absl::Substitute(
                    "the value $0 is negative, but the underlying type $1 is unsigned",
                    P4::Util::toString(constant->value, 0, type->isSigned), type->toString());
            } else {
                extraMsg = absl::Substitute(
                    "the value $0 requires $1 bits but the underlying "
                    "$2 type $3 only contains $4 bits",
                    P4::Util::toString(constant->value, 0, type->isSigned), required,
                    (type->isSigned ? "signed" : "unsigned"), type->toString(), type->size);
            }
            P4::error(ErrorType::ERR_TYPE_ERROR,
                      "%1%: Serialized enum constant value %2% is out of bounds of the underlying "
                      "type %3%; %4%",
                      member, constant->value, serEnum->type, extraMsg);
            return false;
        }
    }
    return true;
}

const IR::Node *TypeInferenceBase::postorder(const IR::SerEnumMember *member) {
    /*
      The type of the member is initially set in the Type_SerEnum preorder visitor.
      Here we check additional constraints and we may correct the member.
      if (done()) return member;
    */
    const auto *serEnum = findContext<IR::Type_SerEnum>();
    CHECK_NULL(serEnum);
    const auto *type = checkUnderlyingEnumType(serEnum->type);
    if (!type || !checkEnumValueInitializer(type, member->value, serEnum, member)) {
        return member;
    }
    const IR::Type *exprType = getType(member->value);
    if (exprType == nullptr) return member;
    auto tvs = unifyCast(member, type, exprType,
                         "Enum member '%1%' has type '%2%' and not the expected type '%3%'",
                         {member, exprType, type});
    if (tvs == nullptr)
        // error already signalled
        return member;
    if (tvs->isIdentity()) {
        if (member != getOriginal()) setType(member, getType(getOriginal()));
        return member;
    }

    ConstantTypeSubstitution cts(tvs.get(), typeMap, this);
    auto newValue = cts.convert(member->value, getChildContext());  // sets type
    IR::Ptr<IR::SerEnumMember> rv = member;
    if (rv->value != newValue) rv = new IR::SerEnumMember(rv->srcInfo, rv->name, newValue);
    if (!typeMap->getType(rv)) setType(rv, getTypeType(serEnum));
    return rv;  // will always be in typeMap, so this won't dangle
}

const IR::Node *TypeInferenceBase::postorder(const IR::P4ValueSet *decl) {
    if (done()) return decl;
    // This is a specialized version of setTypeType
    auto canon = canonicalize(decl->elementType);
    if (canon != nullptr) {
        if (canon != decl->elementType) {
            bool errs = learn(canon, this, getChildContext());
            if (errs) return nullptr;
        }
        if (!canon->is<IR::Type_Newtype>() && !canon->is<IR::Type_Bits>() &&
            !canon->is<IR::Type_SerEnum>() && !canon->is<IR::Type_Boolean>() &&
            !canon->is<IR::Type_Enum>() && !canon->is<IR::Type_Struct>() &&
            !canon->is<IR::Type_Tuple>())
            typeError("%1%: Illegal type for value_set element type", decl->elementType);

        auto tt = new IR::Type_Set(canon);
        setType(getOriginal(), tt);
        setType(decl, tt);
    }
    return decl;
}

}  // namespace P4
