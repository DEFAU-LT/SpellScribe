#pragma once
// stand-in for RE/Skyrim.h (CommonLibSSE-NG v20): only what the plugin uses, same signatures.
#include <array>
#include <functional>
#include <map>
#include <vector>
#include <cstring>
#include <memory>
#include <cstdint>
#include <string_view>

#include "REL/Relocation.h"

namespace RE
{
    using FormID = std::uint32_t;

    class BSFixedString
    {
    public:
        BSFixedString() = default;
        template <class T>
        BSFixedString(const T&) {}
        [[nodiscard]] const char* c_str() const;
        friend bool               operator==(const BSFixedString&, const BSFixedString&);
    };

    template <class T>
    class GPtr
    {
    public:
        T*       get() const;
        T*       operator->() const;
        explicit operator bool() const;
    };

    // ---------------------------------------------------------------- Scaleform
    struct GFxKey
    {
        enum Code : std::uint32_t
        {
            kVoidSymbol = 0,
            kBackspace = 8,
            kTab = 9,
            kReturn = 13,
            kShift = 16,
            kControl = 17,
            kEscape = 27,
            kEnd = 35,
            kHome = 36,
            kLeft = 37,
            kUp = 38,
            kRight = 39,
            kDown = 40,
            kDelete = 46
        };
    };

    struct GFxSpecialKeysState
    {
        std::uint8_t states{ 0 };
    };

    class GFxEvent
    {
    public:
        enum class EventType : std::uint32_t
        {
            kNone,
            kMouseMove,
            kMouseDown,
            kMouseUp,
            kMouseWheel,
            kKeyDown,
            kKeyUp,
            kSceneResize,
            kSetFocus,
            kKillFocus,
            kDoShowMouse,
            kDoHideMouse,
            kDoSetMouseCursor,
            kCharEvent,
            kIMEEvent
        };
        GFxEvent(EventType a_type = EventType::kNone);
        EventType type;
    };

    class GFxKeyEvent : public GFxEvent
    {
    public:
        GFxKeyEvent(EventType a_eventType = EventType::kNone, GFxKey::Code a_keyCode = GFxKey::kVoidSymbol, std::uint8_t a_asciiCode = 0,
            std::uint32_t a_wcharCode = 0, GFxSpecialKeysState a_specialKeyState = {}, std::uint8_t a_keyboardIndex = 0);
    };

    class GFxCharEvent : public GFxEvent
    {
    public:
        GFxCharEvent(EventType a_eventType, std::uint32_t a_wcharCode, std::uint8_t a_keyboardIndex = 0);
    };

    class GFxFunctionHandler;

    class GFxValue
    {
    public:
        GFxValue() = default;
        GFxValue(double);
        GFxValue(bool);
        GFxValue(const char*);
        [[nodiscard]] bool          IsObject() const;
        [[nodiscard]] bool          IsDisplayObject() const;
        [[nodiscard]] bool          IsUndefined() const;
        bool                        GetMember(const char*, GFxValue*) const;
        bool                        Invoke(const char*, GFxValue*, const GFxValue*, std::size_t);
        void                        PushBack(const GFxValue&);
        void                        SetString(const char*);
        void                        SetNumber(double);
        void                        SetBoolean(bool);
        [[nodiscard]] bool          IsString() const;
        [[nodiscard]] bool          IsStringW() const;
        [[nodiscard]] bool          IsNumber() const;
        [[nodiscard]] bool          IsBool() const;
        [[nodiscard]] bool          IsArray() const;
        [[nodiscard]] const char*   GetString() const;
        [[nodiscard]] const wchar_t* GetStringW() const;
        [[nodiscard]] double        GetNumber() const;
        [[nodiscard]] bool          GetBool() const;
        [[nodiscard]] std::uint32_t GetArraySize() const;
        bool                        GetElement(std::uint32_t, GFxValue*) const;
        bool                        SetMember(const char*, const GFxValue&);
        using ObjectVisitFn = std::function<void(const char*, const GFxValue&)>;
        void                        VisitMembers(ObjectVisitFn&&) const;
    };

    template <class T>
    struct GRect
    {
        T left, top, right, bottom;
    };
    using GRectF = GRect<float>;

    class GFxMovie
    {
    public:
        bool GetVariable(GFxValue* a_val, const char* a_path) const;
        bool Invoke(const char* a_methodName, GFxValue* a_result, const GFxValue* a_args, std::uint32_t a_numArgs);
        void CreateString(GFxValue* a_value, const char* a_string);
        void CreateArray(GFxValue* a_value);
        void CreateObject(GFxValue* a_value, const char* a_className = nullptr, const GFxValue* a_args = nullptr, std::uint32_t a_numArgs = 0);
        void CreateFunction(GFxValue* a_value, GFxFunctionHandler* a_function, void* a_userData = nullptr);
    };

    class GFxMovieView : public GFxMovie
    {
    public:
        enum class HEResult : std::uint32_t { kNotHandled, kHandled };
        HEResult HandleEvent(const GFxEvent& a_event);
        GRectF   GetVisibleFrameRect() const;
    };

    class GFxFunctionHandler
    {
    public:
        struct Params
        {
            GFxValue*     retVal;
            GFxMovie*     movie;
            GFxValue*     thisPtr;
            GFxValue*     argsWithThisRef;
            GFxValue*     args;
            std::uint32_t argCount;
            void*         userData;
        };
        virtual ~GFxFunctionHandler() = default;
        virtual void Call(Params& a_params) = 0;
    };


    // ---------------------------------------------------------------- NetImmerse (BookScene)
    struct NiPoint3
    {
        float x{ 0 }, y{ 0 }, z{ 0 };
        NiPoint3() = default;
        NiPoint3(float a_x, float a_y, float a_z) : x(a_x), y(a_y), z(a_z) {}
    };
    struct NiMatrix3
    {
        float entry[3][3];
    };
    class NiTransform
    {
    public:
        NiPoint3  operator*(const NiPoint3& a_point) const;
        NiMatrix3 rotate;
        NiPoint3  translate;
        float     scale;
    };
    class NiRTTI
    {
    public:
        [[nodiscard]] const char* GetName() const;
    };
    template <class T>
    class NiPointer
    {
    public:
        T*       get() const;
        T*       operator->() const;
        explicit operator bool() const;
    };
    class NiNode;
    class BSGeometry;
    class BSTriShape;
    class NiAVObject
    {
    public:
        virtual const NiRTTI* GetRTTI() const;
        virtual NiNode*       AsNode();
        virtual BSGeometry*   AsGeometry();
        virtual BSTriShape*   AsTriShape();
        BSFixedString         name;
        NiTransform           world;
    };
    class NiNode : public NiAVObject
    {
    public:
        std::vector<NiPointer<NiAVObject>>& GetChildren();
    };
    namespace BSGraphics
    {
        struct VertexDesc
        {
            std::uint64_t desc;
        };
        struct TriShape
        {
            std::uint8_t*  rawVertexData;
            std::uint16_t* rawIndexData;
        };
    }
    class NiTransform;
    NiTransform operator*(const NiTransform&, const NiTransform&);
    class NiSkinPartition
    {
    public:
        class Partition
        {
        public:
            BSGraphics::VertexDesc vertexDesc;
            std::uint16_t*         bones;
            std::uint16_t*         triList;
            std::uint16_t          vertices, triangles, numBones, bonesPerVertex;
            BSGraphics::TriShape*  buffData;
        };
        std::uint32_t numPartitions;
        Partition*    partitions;
        std::uint32_t vertexCount;
    };
    class NiSkinData
    {
    public:
        const NiTransform&   GetBoneDataSkinToBone(std::uint32_t a_idx) const;
        const std::uint32_t& GetBoneCount() const;
    };
    class NiSkinInstance
    {
    public:
        NiPointer<NiSkinData>      skinData;
        NiPointer<NiSkinPartition> skinPartition;
        NiAVObject**               bones;
    };
    class BSGeometry : public NiAVObject
    {
    public:
        struct GEOMETRY_RUNTIME_DATA
        {
            NiPointer<NiSkinInstance> skinInstance;
            BSGraphics::TriShape*     rendererData;
            BSGraphics::VertexDesc    vertexDesc;
        };
        GEOMETRY_RUNTIME_DATA& GetGeometryRuntimeData();
    };
    class BSTriShape : public BSGeometry
    {
    public:
        struct TRISHAPE_RUNTIME_DATA
        {
            std::uint16_t triangleCount;
            std::uint16_t vertexCount;
        };
        TRISHAPE_RUNTIME_DATA& GetTrishapeRuntimeData();
    };
    class NiFrustum
    {
    public:
        float fLeft, fRight, fTop, fBottom, fNear, fFar;
        bool  bOrtho;
    };
    class NiCamera : public NiAVObject
    {
    public:
        struct RUNTIME_DATA2
        {
            NiFrustum viewFrustum;
        };
        RUNTIME_DATA2& GetRuntimeData2();
        bool WindowPointToRay(std::int32_t a_x, std::int32_t a_y, NiPoint3& a_origin, NiPoint3& a_dir, float a_windowWidth, float a_windowHeight);
        bool WorldPtToScreenPt3(const NiPoint3& a_point, float& a_xOut, float& a_yOut, float& a_zOut, float a_zeroTolerance);
    };
    class TESBoundObject;
    class TESObjectREFR;
    namespace SendHUDMessage
    {
        void ShowHUDMessage(const char* a_notification, const char* a_soundToPlay = nullptr, bool a_cancelIfAlreadyQueued = true);
        void ShowInventoryChangeMessage(TESBoundObject* a_object, std::int32_t a_count, bool a_added, bool a_playSound, const char* a_objectName = nullptr);
    }
    namespace SendUIMessage
    {
        void SendInventoryUpdateMessage(TESObjectREFR* a_inventoryRef, const TESBoundObject* a_updateObj);
    }

    class MenuCursor
    {
    public:
        struct RUNTIME_DATA
        {
            float        cursorPosX, cursorPosY, safeZoneX, safeZoneY, screenWidthX, screenWidthY;
            std::int32_t showCursorCount;
        };
        static MenuCursor* GetSingleton();
        RUNTIME_DATA&      GetRuntimeData();
        void               SetCursorVisibility(bool a_visible);
    };
    class UIRenderManager
    {
    public:
        static UIRenderManager* GetSingleton();
        NiPointer<NiCamera>     camera;
    };

    // ---------------------------------------------------------------- forms / menus
    class BSString
    {
    public:
        [[nodiscard]] const char* c_str() const;
    };

    namespace BSContainer
    {
        enum class ForEachResult { kContinue, kStop };
    }

    enum class FormType : std::uint8_t { None = 0, Spell = 22, Book = 27, Container = 28, NPC = 43, LeveledItem = 53 };

    // ---------------------------------------------------------------- magic (SpellScribe)
    enum class ActorValue : std::int32_t
    {
        kNone = -1,
        kAlteration = 18,
        kConjuration = 19,
        kDestruction = 20,
        kIllusion = 21,
        kRestoration = 22,
        kHealth = 24,
        kMagicka = 25,
        kStamina = 26,
        kDamageResist = 39,
        kResistFire = 41,
        kResistShock = 42,
        kResistFrost = 43,
        kWaterBreathing = 57,
        kWardPower = 63,
        kMovementNoiseMult = 92,
        kMagickaRateMult = 156
    };
    enum class ACTOR_VALUE_MODIFIER { kPermanent, kTemporary, kDamage };
    class ActorValueOwner
    {
    public:
        virtual float GetActorValue(ActorValue a_akValue) const;
        virtual float GetPermanentActorValue(ActorValue a_akValue) const;
        void          DamageActorValue(ActorValue a_akValue, float a_value);
        virtual void  ModActorValue(ACTOR_VALUE_MODIFIER a_modifier, ActorValue a_akValue, float a_value);
    };
    void PlaySound(const char* a_editorID);

    class TESForm
    {
    public:
        struct RecordFlags
        {
            enum RecordFlag : std::uint32_t { kDeleted = 1 << 5, kTemporary = 1 << 14 };
        };
        struct ChangeFlags
        {
            enum ChangeFlag : std::uint32_t { kFlags = 1 << 0 };
        };
        [[nodiscard]] FormID   GetFormID() const;
        [[nodiscard]] FormID   GetLocalFormID();
        [[nodiscard]] FormType GetFormType() const;
        [[nodiscard]] bool     Is(FormType a_type) const;
        [[nodiscard]] class TESFile* GetFile(std::int32_t a_idx = -1) const;
        [[nodiscard]] bool     IsDeleted() const;
        virtual bool           AddChange(std::uint32_t a_changeFlags);
        static TESForm*        LookupByID(FormID a_formID);
        static TESForm*        LookupByEditorID(std::string_view a_editorID);
        template <class T>
        static T* LookupByID(FormID a_formID);
        template <class T>
        static T* LookupByEditorID(const std::string_view& a_editorID);
        [[nodiscard]] virtual const char* GetFormEditorID() const;
        std::uint32_t formFlags;
    };

    class BGSKeyword;
    class BGSSoundDescriptorForm;
    class TESObjectSTAT
    {
    public:
        [[nodiscard]] const char* GetModel() const;
    };
    struct BOUND_DATA
    {
        std::int16_t v[6];
    };

    class TESBoundObject : public TESForm
    {
    public:
        [[nodiscard]] const char* GetName() const;
        BOUND_DATA                boundData;
    };

    class TESFile
    {
    public:
        [[nodiscard]] std::string_view GetFilename() const;
    };

    class TESDescription
    {
    public:
        void GetDescription(BSString& a_out, TESForm* a_parent, std::uint32_t a_fieldType = 'CSED');
    };

    class EffectSetting
    {
    public:
        enum class Archetype
        {
            kValueModifier = 0, kCureDisease = 3, kCalm = 6, kDemoralize = 7, kFrenzy = 8, kCommandSummoned = 10, kInvisibility = 11, kLight = 12,
            kNightEye = 14, kBoundWeapon = 17, kSummonCreature = 18, kDetectLife = 19, kTelekinesis = 20, kParalysis = 21, kReanimate = 22,
            kSoulTrap = 23, kTurnUndead = 24, kGuide = 25, kCureParalysis = 27, kCurePoison = 29, kCloak = 35, kSlowTime = 37, kRally = 38,
            kSpawnHazard = 40, kEtherealize = 41, kBanish = 42
        };
        struct EffectSettingData
        {
            ActorValue resistVariable;
            ActorValue primaryAV;
        };
        [[nodiscard]] Archetype    GetArchetype() const;
        [[nodiscard]] ActorValue   GetMagickSkill() const;
        [[nodiscard]] std::int32_t GetMinimumSkillLevel() const;
        [[nodiscard]] bool         IsDetrimental() const;
        EffectSettingData          data;
        BSFixedString              magicItemDescription;
    };
    struct Effect
    {
        struct EffectItem
        {
            float magnitude;
        };
        [[nodiscard]] std::uint32_t GetArea() const;
        EffectItem                  effectItem;
        EffectSetting*              baseEffect;
    };
    namespace MagicSystem
    {
        enum class Delivery { kSelf, kTouch, kAimed, kTargetActor, kTargetLocation, kNone };
    }
    class SpellItem : public TESForm, public TESDescription
    {
    public:
        [[nodiscard]] const char*           GetName() const;
        [[nodiscard]] MagicSystem::Delivery GetDelivery() const;
        [[nodiscard]] Effect*               GetCostliestEffectItem() const;
        std::vector<Effect*>                effects;
    };


    struct OBJ_BOOK
    {
        enum class Flag { kNone = 0, kTeachesSpell = 1 << 2 };
        enum class Type { kBookTome = 0 };
        struct Flags
        {
            void reset(Flag);
            void set(Flag);
            operator Flag() const;
        } flags;
        Type type;
    };

    class TESObjectBOOK : public TESBoundObject, public TESDescription
    {
    public:
        static constexpr auto FORMTYPE = FormType::Book;
        void                  SetFullName(const char* a_name);
        [[nodiscard]] const char* GetFullName() const;
        [[nodiscard]] virtual const char* GetModel() const;
        virtual void              SetModel(const char* a_model);
        [[nodiscard]] virtual bool HasKeyword(const BGSKeyword* a_keyword) const;
        bool                      AddKeyword(BGSKeyword* a_keyword);
        void                      ForEachKeyword(const std::function<BSContainer::ForEachResult(BGSKeyword*)>& a_callback) const;
        [[nodiscard]] bool        TeachesSpell() const;
        [[nodiscard]] SpellItem*  GetSpell();
        OBJ_BOOK                  data;
        TESObjectSTAT*            inventoryModel;
        TESDescription            itemCardDescription;
        BGSSoundDescriptorForm*   pickupSound;
        BGSSoundDescriptorForm*   putdownSound;
        float                     weight;
        std::int32_t              value;
    };

    class IFormFactory
    {
    public:
        template <class T>
        static T* Create();
    };

    class ExtraDataList;
    class InventoryEntryData
    {
    public:
        TESBoundObject* object;
        std::int32_t    countDelta;
    };
    struct StandardItemData
    {
        InventoryEntryData* objDesc;
    };
    struct ItemCard
    {
        void SetItem(const InventoryEntryData* a_item, bool a_ignoreStolen);
        GFxValue obj;
    };
    class TESQuest : public TESForm
    {
    public:
        [[nodiscard]] std::uint16_t GetCurrentStageID() const;
        [[nodiscard]] bool          IsCompleted() const;
    };

    struct TESQuestStageEvent
    {
        void*         finishedCallback;
        FormID        formID;
        std::uint16_t stage;
    };

    enum class ITEM_REMOVE_REASON { kRemove, kSteal, kSelling, kDropping, kStoreInContainer, kStoreInTeammate };

    class TESObjectREFR : public TESForm
    {
    public:
        using InventoryCountMap = std::map<TESBoundObject*, std::int32_t>;
        [[nodiscard]] InventoryCountMap GetInventoryCounts(std::function<bool(TESBoundObject&)> a_filter, bool a_noInit = false);
        virtual void RemoveItem(TESBoundObject* a_item, std::int32_t a_count, ITEM_REMOVE_REASON a_reason, ExtraDataList* a_extraList, TESObjectREFR* a_moveToRef,
            const NiPoint3* a_dropLoc = 0, const NiPoint3* a_rotate = 0);
        using InventoryItemMap = std::map<TESBoundObject*, std::pair<std::int32_t, std::unique_ptr<InventoryEntryData>>>;
        [[nodiscard]] TESBoundObject* GetBaseObject();
        [[nodiscard]] const TESBoundObject* GetBaseObject() const;
        [[nodiscard]] bool                  IsDisabled() const;
        void                                Disable();
        void                                Enable(bool a_resetInventory);
        virtual void AddObjectToContainer(TESBoundObject* a_object, ExtraDataList* a_extraList, std::int32_t a_count, TESObjectREFR* a_fromRefr);
        [[nodiscard]] InventoryItemMap GetInventory(std::function<bool(TESBoundObject&)> a_filter, bool a_noInit = false);
    };

    class HUDMenu
    {
    public:
        static constexpr std::string_view MENU_NAME = "HUD Menu";
    };

    class PlayerCharacter : public TESObjectREFR
    {
    public:
        static PlayerCharacter* GetSingleton();
        ActorValueOwner*        AsActorValueOwner();
        float                   GetActorValueModifier(ACTOR_VALUE_MODIFIER a_modifier, ActorValue a_value) const;
        bool                    HasSpell(SpellItem* a_spell) const;
        bool                    AddSpell(SpellItem* a_spell);
        bool                    RemoveSpell(SpellItem* a_spell);
    };

    class TESDataHandler
    {
    public:
        static TESDataHandler* GetSingleton();
        TESForm*               LookupForm(FormID a_localFormID, std::string_view a_modName);
        template <class T>
        T* LookupForm(FormID a_localFormID, std::string_view a_modName);
        template <class T>
        std::vector<T*>& GetFormArray();
    };

    class TES
    {
    public:
        static TES* GetSingleton();
        void        ForEachReference(std::function<BSContainer::ForEachResult(TESObjectREFR*)> a_callback);
    };

    enum class UI_MESSAGE_TYPE : std::uint32_t
    {
        kUpdate,
        kShow,
        kReshow,
        kHide,
        kForceHide,
        kInventoryUpdate,
        kScaleformEvent,
        kUserEvent
    };

    enum class UI_MESSAGE_RESULTS : std::uint32_t
    {
        kHandled,
        kIgnore,
        kPassOn
    };

    template <class E>
    struct EnumSet
    {
        E operator*() const;
    };

    class IUIMessageData
    {
    public:
        virtual ~IUIMessageData() = default;
    };

    class BSUIMessageData : public IUIMessageData
    {
    public:
        BSFixedString fixedStr;
        static void   SendUIStringMessage(const BSFixedString& a_menuName, UI_MESSAGE_TYPE a_type, const BSFixedString& a_strData);
    };

    class UIMessage
    {
    public:
        BSFixedString            menu;
        EnumSet<UI_MESSAGE_TYPE> type;
        IUIMessageData*          data;
    };

    enum class UI_MENU_FLAGS : std::uint32_t
    {
        kNone = 0,
        kUsesCursor = 1 << 2
    };
    class IMenu
    {
    public:
        struct Flags
        {
            void set(UI_MENU_FLAGS);
            void reset(UI_MENU_FLAGS);
        } menuFlags;
        [[nodiscard]] bool UsesCursor() const;
        GPtr<GFxMovieView> uiMovie;
    };
    struct MenuOpenCloseEvent
    {
        BSFixedString menuName;
        bool          opening;
    };
    class CursorMenu
    {
    public:
        static constexpr std::string_view MENU_NAME = "Cursor Menu";
    };
    struct ItemList
    {
        struct Item
        {
            StandardItemData data;
        };
        Item* GetSelectedItem();
        void  Update();
        void  Update(TESObjectREFR* a_owner);
    };
    struct ItemMenuData
    {
        ItemList* itemList;
        ItemCard* itemCard;
    };
    class InventoryMenu : public IMenu
    {
    public:
        static constexpr std::string_view MENU_NAME = "InventoryMenu";
        using RUNTIME_DATA = ItemMenuData;
        RUNTIME_DATA& GetRuntimeData();
    };
    class ContainerMenu : public IMenu
    {
    public:
        static constexpr std::string_view MENU_NAME = "ContainerMenu";
        ItemMenuData& GetRuntimeData();
    };
    class BarterMenu : public IMenu
    {
    public:
        static constexpr std::string_view MENU_NAME = "BarterMenu";
        ItemMenuData& GetRuntimeData();
    };
    class GiftMenu : public IMenu
    {
    public:
        static constexpr std::string_view MENU_NAME = "GiftMenu";
        ItemMenuData& GetRuntimeData();
    };
    struct TESContainerChangedEvent
    {
        FormID       oldContainer;
        FormID       newContainer;
        FormID       baseObj;
        std::int32_t itemCount;
    };
    template <class T>
    class SimpleArray
    {
    public:
        using size_type = std::size_t;
        T*        data() noexcept;
        T*        begin() noexcept;
        T*        end() noexcept;
        size_type size() const noexcept;
        void      resize(size_type a_count);
        T&        operator[](size_type a_pos) noexcept;
    };
    class ContainerItemExtra;
    struct LEVELED_OBJECT
    {
        TESForm*            form;
        std::uint16_t       count;
        std::uint16_t       level;
        std::uint32_t       pad0C;
        ContainerItemExtra* itemExtra;
    };
    class TESLeveledList
    {
    public:
        SimpleArray<LEVELED_OBJECT> entries;
        std::int8_t                 chanceNone;
        std::uint8_t                llFlags;
        std::uint8_t                numEntries;
    };
    class TESContainer
    {
    public:
        bool                       AddObjectToContainer(TESBoundObject* a_object, std::int32_t a_count, TESForm* a_owner);
        [[nodiscard]] std::int32_t GetObjectCount(const TESBoundObject* a_object) const;
        bool                       RemoveObjectFromContainer(TESBoundObject* a_object, std::int32_t a_count);
    };
    class TESObjectCONT : public TESBoundObject, public TESContainer
    {
    public:
        static constexpr auto FORMTYPE = FormType::Container;
    };
    class TESLevItem : public TESBoundObject, public TESLeveledList
    {
    public:
        static constexpr auto FORMTYPE = FormType::LeveledItem;
    };
    class BookMenu : public IMenu
    {
    public:
        static constexpr std::string_view MENU_NAME = "Book Menu";
        struct RUNTIME_DATA
        {
            GPtr<GFxMovieView>    book;
            NiPointer<NiAVObject> bookModel;
            NiPointer<BSGeometry> pageTextGeo;
        };
        RUNTIME_DATA&         GetRuntimeData();
        static TESObjectBOOK* GetTargetForm();
    };
    inline constexpr std::array<REL::VariantID, 1> VTABLE_BookMenu{ REL::VariantID(0, 0, 0) };

    class Console
    {
    public:
        static constexpr std::string_view MENU_NAME = "Console";
    };

    class MainMenu
    {
    public:
        static constexpr std::string_view MENU_NAME = "Main Menu";
    };
    template <class T>
    class BSTEventSink;
    class UI
    {
    public:
        static UI* GetSingleton();
        bool       GameIsPaused();
        template <class T>
        GPtr<T> GetMenu();
        bool    IsMenuOpen(std::string_view a_menuName) const;
        GPtr<GFxMovieView> GetMovieView(std::string_view a_menuName) const;
        std::vector<GPtr<IMenu>> menuStack;
        template <class T>
        void AddEventSink(BSTEventSink<T>* a_sink);
    };

    class UIMessageQueue
    {
    public:
        static UIMessageQueue* GetSingleton();
        void                   AddMessage(const BSFixedString& a_menu, UI_MESSAGE_TYPE a_type, IUIMessageData* a_data);
    };

    class ControlMap
    {
    public:
        static ControlMap* GetSingleton();
        void               AllowTextInput(bool a_allow);
    };

    class UserEvents
    {
    public:
        static UserEvents* GetSingleton();
        BSFixedString      accept;
        BSFixedString      cancel;
        BSFixedString      prevPage;
        BSFixedString      nextPage;
        BSFixedString      leftEquip;
        BSFixedString      rightEquip;
    };

    // ---------------------------------------------------------------- input
    enum class INPUT_DEVICE : std::uint32_t
    {
        kKeyboard,
        kMouse,
        kGamepad
    };

    class CharEvent;
    class ButtonEvent;

    enum class INPUT_EVENT_TYPE : std::uint32_t
    {
        kButton = 0,
        kMouseMove,
        kChar
    };

    class InputEvent
    {
    public:
        [[nodiscard]] INPUT_EVENT_TYPE GetEventType() const;
        [[nodiscard]] INPUT_DEVICE GetDevice() const;
        CharEvent*                 AsCharEvent();
        const CharEvent*           AsCharEvent() const;
        ButtonEvent*               AsButtonEvent();
        const ButtonEvent*         AsButtonEvent() const;
        InputEvent*                next;
    };

    class CharEvent : public InputEvent
    {
    public:
        std::uint32_t keyCode;
    };

    class ButtonEvent : public InputEvent
    {
    public:
        [[nodiscard]] std::uint32_t GetIDCode() const;
        [[nodiscard]] bool          IsDown() const;
        [[nodiscard]] bool          IsHeld() const;
        [[nodiscard]] bool          IsUp() const;
        [[nodiscard]] float         HeldDuration() const;
    };

    enum class BSEventNotifyControl : std::uint32_t
    {
        kContinue,
        kStop
    };

    template <class T>
    class BSTEventSource
    {
    public:
        void SendEvent(const T* a_event);
    };

    template <class T>
    class BSTEventSink
    {
    public:
        virtual ~BSTEventSink() = default;
        virtual BSEventNotifyControl ProcessEvent(const T* a_event, BSTEventSource<T>* a_source) = 0;
    };

    class ScriptEventSourceHolder
    {
    public:
        static ScriptEventSourceHolder* GetSingleton();
        template <class T>
        void AddEventSink(BSTEventSink<T>* a_sink);
    };

    class BSWin32KeyboardDevice
    {
    public:
        [[nodiscard]] bool IsPressed(std::uint32_t a_keyCode) const;
    };

    class BSInputDeviceManager
    {
    public:
        static BSInputDeviceManager* GetSingleton();
        BSWin32KeyboardDevice*       GetKeyboard();
        template <class T>
        void AddEventSink(BSTEventSink<T>* a_sink);
    };
}
