#include "engine/TomeCards.h"

#include "engine/Tomes.h"

namespace engine::TomeCards
{
    namespace
    {
        constexpr const char* kOwn = "UpdateItemCardInfo";
        constexpr const char* kKept = "SpellScribe_UpdateItemCardInfo";  // the menu's own, kept beside ours

        // the item menu whose movie is a_movie: its item list and card
        bool FindMenu(RE::GFxMovie* a_movie, RE::ItemList*& a_list, RE::ItemCard*& a_card)
        {
            auto* ui = RE::UI::GetSingleton();
            if (!ui) {
                return false;
            }
            const auto check = [&](auto a_menu) {
                if (a_menu && a_menu->uiMovie.get() == a_movie) {
                    a_list = a_menu->GetRuntimeData().itemList;
                    a_card = a_menu->GetRuntimeData().itemCard;
                    return true;
                }
                return false;
            };
            return check(ui->GetMenu<RE::InventoryMenu>()) || check(ui->GetMenu<RE::ContainerMenu>()) ||
                   check(ui->GetMenu<RE::BarterMenu>()) || check(ui->GetMenu<RE::GiftMenu>());
        }

        class Wrapper final : public RE::GFxFunctionHandler
        {
        public:
            void Call(Params& a_params) override
            {
                RE::ItemList* list = nullptr;
                RE::ItemCard* card = nullptr;
                if (a_params.argCount > 0 && a_params.args[0].IsObject() && FindMenu(a_params.movie, list, card) && list && card) {
                    auto* item = list->GetSelectedItem();
                    auto* entry = item ? item->data.objDesc : nullptr;
                    auto* book = entry && entry->object && entry->object->Is(RE::FormType::Book) ? static_cast<RE::TESObjectBOOK*>(entry->object) : nullptr;
                    if (book && Tomes::IsTome(book->GetFormID())) {
                        // SetItem makes the card as a new object, so the spell card's fields are copied onto the one
                        // the menu is given; its count, value (a shop's price) and stolen mark stay as the menu set them
                        book->data.flags.set(RE::OBJ_BOOK::Flag::kTeachesSpell);
                        card->SetItem(entry, false);
                        book->data.flags.reset(RE::OBJ_BOOK::Flag::kTeachesSpell);
                        std::vector<std::pair<std::string, RE::GFxValue>> fields;
                        card->obj.VisitMembers([&](const char* a_name, const RE::GFxValue& a_val) {
                            const std::string_view name = a_name;
                            if (name != "count" && name != "value" && name != "stolen") {
                                fields.emplace_back(a_name, a_val);
                            }
                        });
                        for (auto& [name, val] : fields) {
                            a_params.args[0].SetMember(name.c_str(), val);
                        }
                        card->obj = a_params.args[0];
                    }
                }
                if (a_params.thisPtr) {
                    a_params.thisPtr->Invoke(kKept, a_params.retVal, a_params.args, a_params.argCount);
                }
            }
        };

        Wrapper g_wrapper;

        void Wrap(std::string_view a_menu)
        {
            auto* ui = RE::UI::GetSingleton();
            if (!ui) {
                return;
            }
            const auto   movie = ui->GetMovieView(a_menu);
            RE::GFxValue menu, own, kept;
            if (!movie || !movie->GetVariable(&menu, "_root.Menu_mc") || !menu.IsObject()) {
                return;
            }
            if (menu.GetMember(kKept, &kept) && !kept.IsUndefined()) {
                return;  // this movie is wrapped already
            }
            if (!menu.GetMember(kOwn, &own) || !own.IsObject()) {
                logger::info("Tome cards: {} has no {} (another menu mod?): tome cards stay as they are", a_menu, kOwn);
                return;
            }
            RE::GFxValue fn;
            movie->CreateFunction(&fn, &g_wrapper);
            menu.SetMember(kKept, own);
            menu.SetMember(kOwn, fn);
        }

        class MenuSink final : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
        {
        public:
            RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
            {
                if (!a_event || !a_event->opening) {
                    return RE::BSEventNotifyControl::kContinue;
                }
                const std::string_view name = a_event->menuName.c_str();
                if (name == RE::InventoryMenu::MENU_NAME || name == RE::ContainerMenu::MENU_NAME || name == RE::BarterMenu::MENU_NAME ||
                    name == RE::GiftMenu::MENU_NAME) {
                    std::string menu(name);
                    SKSE::GetTaskInterface()->AddUITask([menu] { Wrap(menu); });
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };

        MenuSink g_menuSink;
    }

    void Install()
    {
        if (auto* ui = RE::UI::GetSingleton()) {
            ui->AddEventSink<RE::MenuOpenCloseEvent>(&g_menuSink);
            logger::info("Tome cards: spell tomes show their spell card in item menus");
        }
    }
}
